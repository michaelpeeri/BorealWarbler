#!/bin/env bash

docker run --rm \
  -u "$(id -u):$(id -g)" \
  -v "$(pwd)":/workspace \
  modm-stm32h5:latest \
  bash -c "lbuild build && scons"