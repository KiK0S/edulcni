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
#ifdef EDULCNI_VAR
#undef EDULCNI_VAR
#endif
#ifdef EDULCNI_READ
#undef EDULCNI_READ
#endif
#ifdef EDULCNI_WRITE
#undef EDULCNI_WRITE
#endif
#ifdef EDULCNI_PTR
#undef EDULCNI_PTR
#endif

#define EDULCNI_VIS(expression)                                                \
    do {                                                                      \
        if (::edulcni::live::enabled()) {                                     \
            ::edulcni::live::ensure_initialized();                            \
            ::edulcni::live::SourceScope edulcni_source_scope_(               \
                __FILE__, __LINE__, #expression);                             \
            (void)(expression);                                               \
        }                                                                     \
    } while (false)

#define EDULCNI_VIS_SCOPE(expression) EDULCNI_VIS(expression)
#define EDULCNI_VIS_BATCH(expression) EDULCNI_VIS(expression)

#define EDULCNI_STEP(label)                                                    \
    do {                                                                      \
        if (::edulcni::live::enabled()) {                                     \
            ::edulcni::live::SourceScope edulcni_source_scope_(               \
                __FILE__, __LINE__, #label);                                  \
            ::edulcni::live::step(label);                                     \
        }                                                                     \
    } while (false)

#define EDULCNI_VIS_STEP(...) EDULCNI_STEP(__VA_ARGS__)

#define EDULCNI_VAR(...)                                                     \
    ::edulcni::debug::var(#__VA_ARGS__, __FILE__, __LINE__, __VA_ARGS__)

#define EDULCNI_READ(...)                                                    \
    ::edulcni::debug::read(                                                  \
        std::cin, #__VA_ARGS__, __FILE__, __LINE__, __VA_ARGS__)

#define EDULCNI_WRITE(...)                                                   \
    ::edulcni::debug::write(                                                 \
        std::cout, #__VA_ARGS__, __FILE__, __LINE__, __VA_ARGS__)

#define EDULCNI_PTR(name, object, initial)                                   \
    auto name = ::edulcni::live::make_tracked_position(                      \
        #name, #object, object, initial, __FILE__, __LINE__)

#else

#ifndef EDULCNI_PTR
#define EDULCNI_PTR(name, object, initial) auto name = (initial)
#endif

#endif
