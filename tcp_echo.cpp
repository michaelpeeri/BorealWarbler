#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "lwip/ip_addr.h"
#include "lwip/pbuf.h"
#include "lwip/tcp.h"

#include "tcp_echo.h"

#define ECHO_PORT 5000

/* Received bytes are held here until echoed. They are only acknowledged to the
 * peer (tcp_recved) once forwarded, so the buffer never needs more than the
 * advertised receive window. */
#define ECHO_BUF_SIZE TCP_WND

static struct tcp_pcb *client;
static uint8_t buf[ECHO_BUF_SIZE];
static uint16_t buf_len;
static bool peer_closed;

static void
client_release(void)
{
	if (client != NULL) {
		tcp_recv(client, NULL);
		tcp_sent(client, NULL);
		tcp_err(client, NULL);
	}
	client = NULL;
	buf_len = 0;
	peer_closed = false;
}

static void
echo_flush(void)
{
	if (client == NULL) {
		return;
	}

	if (buf_len > 0) {
		uint16_t n = tcp_sndbuf(client);
		if (n > buf_len) {
			n = buf_len;
		}
		if (n > 0 && tcp_write(client, buf, n, TCP_WRITE_FLAG_COPY) == ERR_OK) {
			tcp_recved(client, n);
			memmove(buf, buf + n, buf_len - n);
			buf_len -= n;
			tcp_output(client);
		}
	}

	if (peer_closed && buf_len == 0) {
		struct tcp_pcb *pcb = client;
		client_release();
		if (tcp_close(pcb) != ERR_OK) {
			tcp_abort(pcb);
		}
	}
}

static err_t
on_sent(void *arg, struct tcp_pcb *pcb, uint16_t len)
{
	(void)arg;
	(void)pcb;
	(void)len;
	echo_flush();
	return ERR_OK;
}

static void
on_err(void *arg, err_t err)
{
	(void)arg;
	(void)err;
	client = NULL;
	buf_len = 0;
	peer_closed = false;
}

static err_t
on_recv(void *arg, struct tcp_pcb *pcb, struct pbuf *p, err_t err)
{
	(void)arg;
	(void)pcb;
	(void)err;

	if (p == NULL) {
		peer_closed = true;
		echo_flush();
		return ERR_OK;
	}

	if (p->tot_len > ECHO_BUF_SIZE - buf_len) {
		pbuf_free(p);
		client_release();
		return ERR_ABRT;
	}

	pbuf_copy_partial(p, buf + buf_len, p->tot_len, 0);
	buf_len += p->tot_len;
	pbuf_free(p);
	echo_flush();
	return ERR_OK;
}

static err_t
on_accept(void *arg, struct tcp_pcb *newpcb, err_t err)
{
	(void)arg;
	if (err != ERR_OK || newpcb == NULL) {
		return ERR_VAL;
	}
	if (client != NULL) {
		return ERR_ABRT;
	}

	client = newpcb;
	buf_len = 0;
	peer_closed = false;
	tcp_recv(newpcb, on_recv);
	tcp_sent(newpcb, on_sent);
	tcp_err(newpcb, on_err);
	return ERR_OK;
}

void
tcp_echo_init(void)
{
	struct tcp_pcb *pcb = tcp_new();
	if (pcb == NULL) {
		return;
	}
	if (tcp_bind(pcb, IP_ADDR_ANY, ECHO_PORT) != ERR_OK) {
		tcp_close(pcb);
		return;
	}
	struct tcp_pcb *listener = tcp_listen_with_backlog(pcb, TCP_LISTEN_BACKLOG);
	if (listener == NULL) {
		return;
	}
	tcp_accept(listener, on_accept);
}

void
tcp_echo_task(void)
{
	echo_flush();
}
