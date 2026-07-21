#pragma once

#ifdef EDULCNI_ENABLED

#include "edulcni.hpp"

#ifdef EDULCNI_VIS
#undef EDULCNI_VIS
#endif
#ifdef EDULCNI_VIS_SCOPE
#undef EDULCNI_VIS_SCOPE
#endif
#ifdef EDULCNI_VIS_BATCH
#undef EDULCNI_VIS_BATCH
#endif
#ifdef EDULCNI_STEP
#undef EDULCNI_STEP
#endif
#ifdef EDULCNI_VIS_STEP
#undef EDULCNI_VIS_STEP
#endif

#define EDULCNI_VIS(expression)                                                \
    do {                                                                      \
        if (::edulcni::live::enabled()) {                                     \
            ::edulcni::live::ensure_initialized();                            \
            (void)(expression);                                               \
        }                                                                     \
    } while (false)

#define EDULCNI_VIS_SCOPE(expression) EDULCNI_VIS(expression)
#define EDULCNI_VIS_BATCH(expression) EDULCNI_VIS(expression)

#define EDULCNI_STEP(label)                                                    \
    do {                                                                      \
        if (::edulcni::live::enabled()) {                                     \
            ::edulcni::live::step(label);                                     \
        }                                                                     \
    } while (false)

#define EDULCNI_VIS_STEP(...) EDULCNI_STEP(__VA_ARGS__)

#endif
