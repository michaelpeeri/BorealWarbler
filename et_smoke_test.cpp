#include <executorch/runtime/core/portable_type/tensor.h>
#include <executorch/runtime/core/portable_type/tensor_impl.h>

#include "et_smoke_test.h"

using executorch::runtime::etensor::ScalarType;
using executorch::runtime::etensor::Tensor;
using executorch::runtime::etensor::TensorImpl;

bool
et_smoke_test(void)
{
    float data[2 * 3] = {1.f, 2.f, 3.f, 4.f, 5.f, 6.f};
    TensorImpl::SizesType sizes[2]        = {2, 3};
    TensorImpl::DimOrderType dim_order[2] = {0, 1};
    TensorImpl::StridesType strides[2]    = {3, 1};

    TensorImpl impl(ScalarType::Float, 2, sizes, data, dim_order, strides);
    Tensor tensor(&impl);

    return tensor.dim() == 2 && tensor.numel() == 6   &&
           tensor.const_data_ptr<float>()[0]   == 1.f &&
           tensor.const_data_ptr<float>()[5]   == 6.f;
}
