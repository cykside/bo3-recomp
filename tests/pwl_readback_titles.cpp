// Which titles read a resolve's copy back through the console's curve
// (bindings::kPiecewiseReadBack): compiled once as each title and with what
// that title is to have (tests/CMakeLists.txt), so a title that gains or
// loses it by an edit to the condition does not build.
//
// The definitions are a title's own as the top CMakeLists.txt gives them,
// made here: built from the top, this file comes with those of the title
// being built.
#undef MW3_TITLE
#undef COD4_TITLE
#undef AW_TITLE
#undef BO3_TITLE
#if defined(PWL_AS_MW3) || defined(PWL_AS_COD4) || defined(PWL_AS_AW) || defined(PWL_AS_BO3)
#define MW3_TITLE 1
#endif
#ifdef PWL_AS_COD4
#define COD4_TITLE 1
#endif
#ifdef PWL_AS_AW
#define AW_TITLE 1
#endif
#ifdef PWL_AS_BO3
#define BO3_TITLE 1
#endif
#include "bindings.h"

static_assert(vk::bindings::kPiecewiseReadBack == bool(PWL_EXPECT_READBACK),
              "this title's kPiecewiseReadBack is not what tests/CMakeLists.txt says it is");
// The bit that asks for it is above the sampler's index.
static_assert(vk::bindings::kHandlePiecewise >> vk::bindings::kHandleImageBits >= vk::bindings::kSamplerCount);
