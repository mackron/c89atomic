/*
Tests basic logic of all atomic functions. Does not test atomicity.
*/
#include <stdio.h>
#include <string.h>

/*#define C89ATOMIC_MODERN_GCC*/
/*#define C89ATOMIC_LEGACY_GCC*/
/*#define C89ATOMIC_LEGACY_GCC_ASM*/
/*#define C89ATOMIC_MODERN_MSVC*/
/*#define C89ATOMIC_LEGACY_MSVC*/
/*#define C89ATOMIC_LEGACY_MSVC_ASM*/
#include "../c89atomic.c"

#include "../extras/c89atomic_deque.c"
#include "../extras/c89atomic_bitmap_allocator.c"
#include "../extras/c89atomic_ring_buffer.c"

#include "../external/c89thread/c89thread.c"

#if defined(__clang__) || (defined(__GNUC__) && (__GNUC__ > 4 || (__GNUC__ == 4 && __GNUC_MINOR__ >= 6)))
    #pragma GCC diagnostic push
    #pragma GCC diagnostic ignored "-Wlong-long"
    #if defined(__clang__)
        #pragma GCC diagnostic ignored "-Wc++11-long-long"
    #endif
#endif

#if defined(_MSC_VER) || defined(__BORLANDC__)
    #define C89ATOMIC_ULL(x) (c89atomic_uint64)(x##i64)
#else
    #define C89ATOMIC_ULL(x) (c89atomic_uint64)(x##ULL)
#endif

#if defined(_WIN32)
#include <windows.h>

#ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
#define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
#endif

static void enable_colored_output(void)
{
    HANDLE hOut;
    DWORD mode;

    hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hOut == INVALID_HANDLE_VALUE) {
        return;
    }

    if (!GetConsoleMode(hOut, &mode)) {
        return;
    }

    SetConsoleMode(hOut, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
}
#else
static void enable_colored_output(void)
{
    /* Do nothing. */
}
#endif


#define PRINT_WIDTH 40

/* Need to use a non-0 value for the old value to test byte ordering stuff properly. */
#define OLD_VAL 42

static int g_ErrorCount = 0;

const char* c89atomic_memory_order_to_string(c89atomic_memory_order order)
{
    switch (order)
    {
        case c89atomic_memory_order_relaxed: return "c89atomic_memory_order_relaxed";
        case c89atomic_memory_order_consume: return "c89atomic_memory_order_consume";
        case c89atomic_memory_order_acquire: return "c89atomic_memory_order_acquire";
        case c89atomic_memory_order_release: return "c89atomic_memory_order_release";
        case c89atomic_memory_order_acq_rel: return "c89atomic_memory_order_acq_rel";
        case c89atomic_memory_order_seq_cst: return "c89atomic_memory_order_seq_cst";
    }

    return "[unknown memory order]";
}


void c89atomic_test_passed(void)
{
    printf("\033[32mPASSED\033[0m\n");
}

void c89atomic_test_failed(void)
{
    printf("\033[31mFAILED\033[0m\n");
    g_ErrorCount += 1;
}


#define c89atomic_test__basic__flag_test_and_set_explicit(order) \
{ \
    printf("    %-*s", PRINT_WIDTH, c89atomic_memory_order_to_string(order)); \
    { \
        c89atomic_flag a = 0; \
        c89atomic_flag b = 0; \
        c89atomic_flag r = c89atomic_flag_test_and_set_explicit(&b, order); \
        if (a == r && b == 1) { \
            c89atomic_test_passed(); \
        } else { \
            c89atomic_test_failed(); \
        } \
    } \
}

void c89atomic_test__basic__flag_test_and_set(void)
{
    printf("c89atomic_flag_test_and_set():\n");

    c89atomic_test__basic__flag_test_and_set_explicit(c89atomic_memory_order_relaxed);
    /*c89atomic_test__basic__flag_test_and_set_explicit(c89atomic_memory_order_consume);*/
    c89atomic_test__basic__flag_test_and_set_explicit(c89atomic_memory_order_acquire);
    c89atomic_test__basic__flag_test_and_set_explicit(c89atomic_memory_order_release);
    c89atomic_test__basic__flag_test_and_set_explicit(c89atomic_memory_order_acq_rel);
    c89atomic_test__basic__flag_test_and_set_explicit(c89atomic_memory_order_seq_cst);

    printf("\n");
}

#define c89atomic_test__basic__flag_clear_explicit(order) \
{ \
    printf("    %-*s", PRINT_WIDTH, c89atomic_memory_order_to_string(order)); \
    { \
        c89atomic_flag a = 1; \
        c89atomic_flag_clear_explicit(&a, order); \
        if (a == 0) { \
            c89atomic_test_passed(); \
        } else { \
            c89atomic_test_failed(); \
        } \
    } \
}

void c89atomic_test__basic__flag_clear(void)
{
    printf("c89atomic_flag_clear():\n");

    c89atomic_test__basic__flag_clear_explicit(c89atomic_memory_order_relaxed);
    c89atomic_test__basic__flag_clear_explicit(c89atomic_memory_order_release);
    c89atomic_test__basic__flag_clear_explicit(c89atomic_memory_order_seq_cst);

    printf("\n");
}

#define c89atomic_test__basic__flag_load_explicit(order) \
{ \
    printf("    %-*s", PRINT_WIDTH, c89atomic_memory_order_to_string(order)); \
    { \
        c89atomic_flag a = 42; \
        c89atomic_flag b = c89atomic_flag_load_explicit(&a, order); \
        if (a == b) { \
            c89atomic_test_passed(); \
        } else { \
            c89atomic_test_failed(); \
        } \
    } \
}

void c89atomic_test__basic__flag_load(void)
{
    printf("c89atomic_flag_load():\n");

    c89atomic_test__basic__flag_load_explicit(c89atomic_memory_order_relaxed);
    c89atomic_test__basic__flag_load_explicit(c89atomic_memory_order_consume);
    c89atomic_test__basic__flag_load_explicit(c89atomic_memory_order_acquire);
    /*c89atomic_test__basic__flag_load_explicit(c89atomic_memory_order_release);*/
    /*c89atomic_test__basic__flag_load_explicit(c89atomic_memory_order_acq_rel);*/
    c89atomic_test__basic__flag_load_explicit(c89atomic_memory_order_seq_cst);

    printf("\n");
}


#define c89atomic_test__basic_load_explicit(sizeInBits, src, order) \
{ \
    printf("    %-*s", PRINT_WIDTH, c89atomic_memory_order_to_string(order)); \
    { \
        c89atomic_uint##sizeInBits a = src; \
        c89atomic_uint##sizeInBits b = c89atomic_load_explicit_##sizeInBits(&a, order); \
        if (a == b) { \
            c89atomic_test_passed(); \
        } else { \
            c89atomic_test_failed(); \
        } \
    } \
}

#define c89atomic_test__basic_load_n(sizeInBits, src) \
{ \
    printf("c89atomic_load_%d():\n", sizeInBits); \
    c89atomic_test__basic_load_explicit(sizeInBits, src, c89atomic_memory_order_relaxed); \
    c89atomic_test__basic_load_explicit(sizeInBits, src, c89atomic_memory_order_consume); \
    c89atomic_test__basic_load_explicit(sizeInBits, src, c89atomic_memory_order_acquire); \
    /*c89atomic_test__basic_load_explicit(sizeInBits, src, c89atomic_memory_order_release);*/ \
    /*c89atomic_test__basic_load_explicit(sizeInBits, src, c89atomic_memory_order_acq_rel);*/ \
    c89atomic_test__basic_load_explicit(sizeInBits, src, c89atomic_memory_order_seq_cst); \
}

void c89atomic_test__basic__load(void)
{
    c89atomic_test__basic_load_n(8,  123);
    c89atomic_test__basic_load_n(16, 1234);
    c89atomic_test__basic_load_n(32, 123456);
    c89atomic_test__basic_load_n(64, C89ATOMIC_ULL(123456789012));
    printf("\n");
}


#define c89atomic_test__basic_store_explicit(sizeInBits, src, order) \
{ \
    printf("    %-*s", PRINT_WIDTH, c89atomic_memory_order_to_string(order)); \
    { \
        c89atomic_uint##sizeInBits a = OLD_VAL; \
        c89atomic_uint##sizeInBits b = src; \
        c89atomic_store_explicit_##sizeInBits(&a, b, order); \
        if (b == a) { \
            c89atomic_test_passed(); \
        } else { \
            c89atomic_test_failed(); \
        } \
    } \
}

#define c89atomic_test__basic_store_n(sizeInBits, src) \
{ \
    printf("c89atomic_store_%d():\n", sizeInBits); \
    c89atomic_test__basic_store_explicit(sizeInBits, src, c89atomic_memory_order_relaxed); \
    /*c89atomic_test__basic_store_explicit(sizeInBits, src, c89atomic_memory_order_consume);*/ \
    /*c89atomic_test__basic_store_explicit(sizeInBits, src, c89atomic_memory_order_acquire);*/ \
    c89atomic_test__basic_store_explicit(sizeInBits, src, c89atomic_memory_order_release); \
    /*c89atomic_test__basic_store_explicit(sizeInBits, src, c89atomic_memory_order_acq_rel);*/ \
    c89atomic_test__basic_store_explicit(sizeInBits, src, c89atomic_memory_order_seq_cst); \
}

void c89atomic_test__basic__store(void)
{
    c89atomic_test__basic_store_n(8,  123);
    c89atomic_test__basic_store_n(16, 1234);
    c89atomic_test__basic_store_n(32, 123456);
    c89atomic_test__basic_store_n(64, C89ATOMIC_ULL(123456789012));
    printf("\n");
}


#define c89atomic_test__basic_exchange_explicit(sizeInBits, src, order) \
{ \
    printf("    %-*s", PRINT_WIDTH, c89atomic_memory_order_to_string(order)); \
    { \
        c89atomic_uint##sizeInBits a = OLD_VAL; \
        c89atomic_uint##sizeInBits b = OLD_VAL; \
        c89atomic_uint##sizeInBits c = src; \
        c89atomic_uint##sizeInBits r = c89atomic_exchange_explicit_##sizeInBits(&b, c, order); \
        if (r == a && b == c) { \
            c89atomic_test_passed(); \
        } else { \
            c89atomic_test_failed(); \
        } \
    } \
}

#define c89atomic_test__basic_exchange_n(sizeInBits, src) \
{ \
    printf("c89atomic_exchange_%d():\n", sizeInBits); \
    c89atomic_test__basic_exchange_explicit(sizeInBits, src, c89atomic_memory_order_relaxed); \
    /*c89atomic_test__basic_exchange_explicit(sizeInBits, src, c89atomic_memory_order_consume);*/ \
    c89atomic_test__basic_exchange_explicit(sizeInBits, src, c89atomic_memory_order_acquire); \
    c89atomic_test__basic_exchange_explicit(sizeInBits, src, c89atomic_memory_order_release); \
    c89atomic_test__basic_exchange_explicit(sizeInBits, src, c89atomic_memory_order_acq_rel); \
    c89atomic_test__basic_exchange_explicit(sizeInBits, src, c89atomic_memory_order_seq_cst); \
}

void c89atomic_test__basic__exchange(void)
{
    c89atomic_test__basic_exchange_n(8,  123);
    c89atomic_test__basic_exchange_n(16, 1234);
    c89atomic_test__basic_exchange_n(32, 123456);
    c89atomic_test__basic_exchange_n(64, C89ATOMIC_ULL(123456789012));
    printf("\n");
}


#define c89atomic_test__basic_compare_exchange_strong_explicit(sizeInBits, src, orderSuccess, orderFailure) \
{ \
    printf("    %s, %s ", c89atomic_memory_order_to_string(orderSuccess), c89atomic_memory_order_to_string(orderFailure)); \
    { \
        c89atomic_uint##sizeInBits a = OLD_VAL; \
        c89atomic_uint##sizeInBits b = OLD_VAL; \
        c89atomic_uint##sizeInBits c = src; \
        c89atomic_bool r = c89atomic_compare_exchange_strong_explicit_##sizeInBits(&a, &b, c, orderSuccess, orderFailure); \
        if (a == c && b == OLD_VAL && r == 1) { \
            /* Negative case. Expecting a to remain unchanged, b to be set to OLD_VAL (previous value of a) and the result to be false. */ \
            a = OLD_VAL; \
            b = (c89atomic_uint##sizeInBits)(a + 1); \
            r = c89atomic_compare_exchange_strong_explicit_##sizeInBits(&a, &b, c, orderSuccess, orderFailure); \
            if (a == OLD_VAL && b == OLD_VAL && r == 0) { \
                c89atomic_test_passed(); \
            } else { \
                c89atomic_test_failed(); \
            } \
        } else { \
            c89atomic_test_failed(); \
        } \
    } \
}

#define c89atomic_test__basic_compare_exchange_strong_n(sizeInBits, src) \
{ \
    printf("c89atomic_compare_exchange_%d():\n", sizeInBits); \
    c89atomic_test__basic_compare_exchange_strong_explicit(sizeInBits, src, c89atomic_memory_order_relaxed, c89atomic_memory_order_relaxed); \
    c89atomic_test__basic_compare_exchange_strong_explicit(sizeInBits, src, c89atomic_memory_order_consume, c89atomic_memory_order_consume); \
    c89atomic_test__basic_compare_exchange_strong_explicit(sizeInBits, src, c89atomic_memory_order_acquire, c89atomic_memory_order_acquire); \
    c89atomic_test__basic_compare_exchange_strong_explicit(sizeInBits, src, c89atomic_memory_order_release, c89atomic_memory_order_acquire); \
    c89atomic_test__basic_compare_exchange_strong_explicit(sizeInBits, src, c89atomic_memory_order_acq_rel, c89atomic_memory_order_acquire); \
    c89atomic_test__basic_compare_exchange_strong_explicit(sizeInBits, src, c89atomic_memory_order_seq_cst, c89atomic_memory_order_seq_cst); \
}

void c89atomic_test__basic__compare_exchange_strong(void)
{
    c89atomic_test__basic_compare_exchange_strong_n(8,  123);
    c89atomic_test__basic_compare_exchange_strong_n(16, 1234);
    c89atomic_test__basic_compare_exchange_strong_n(32, 123456);
    c89atomic_test__basic_compare_exchange_strong_n(64, C89ATOMIC_ULL(123456789012));
    printf("\n");
}


#define c89atomic_test__basic_compare_exchange_weak_explicit(sizeInBits, src, orderSuccess, orderFailure) \
{ \
    printf("    %s, %s ", c89atomic_memory_order_to_string(orderSuccess), c89atomic_memory_order_to_string(orderFailure)); \
    { \
        c89atomic_uint##sizeInBits a = OLD_VAL; \
        c89atomic_uint##sizeInBits b = OLD_VAL; \
        c89atomic_uint##sizeInBits c = src; \
        c89atomic_bool r = c89atomic_compare_exchange_weak_explicit_##sizeInBits(&a, &b, c, orderSuccess, orderFailure); \
        if (a == c && b == OLD_VAL && r == 1) { \
            /* Negative case. Expecting a to remain unchanged, b to be set to OLD_VAL (previous value of a) and the result to be false. */ \
            a = OLD_VAL; \
            b = (c89atomic_uint##sizeInBits)(a + 1); \
            r = c89atomic_compare_exchange_weak_explicit_##sizeInBits(&a, &b, c, orderSuccess, orderFailure); \
            if (a == OLD_VAL && b == OLD_VAL && r == 0) { \
                c89atomic_test_passed(); \
            } else { \
                c89atomic_test_failed(); \
            } \
        } else { \
            c89atomic_test_failed(); \
        } \
    } \
}

#define c89atomic_test__basic_compare_exchange_weak_n(sizeInBits, src) \
{ \
    printf("c89atomic_compare_exchange_weak_%d():\n", sizeInBits); \
    c89atomic_test__basic_compare_exchange_weak_explicit(sizeInBits, src, c89atomic_memory_order_relaxed, c89atomic_memory_order_relaxed); \
    c89atomic_test__basic_compare_exchange_weak_explicit(sizeInBits, src, c89atomic_memory_order_consume, c89atomic_memory_order_consume); \
    c89atomic_test__basic_compare_exchange_weak_explicit(sizeInBits, src, c89atomic_memory_order_acquire, c89atomic_memory_order_acquire); \
    c89atomic_test__basic_compare_exchange_weak_explicit(sizeInBits, src, c89atomic_memory_order_release, c89atomic_memory_order_acquire); \
    c89atomic_test__basic_compare_exchange_weak_explicit(sizeInBits, src, c89atomic_memory_order_acq_rel, c89atomic_memory_order_acquire); \
    c89atomic_test__basic_compare_exchange_weak_explicit(sizeInBits, src, c89atomic_memory_order_seq_cst, c89atomic_memory_order_seq_cst); \
}

void c89atomic_test__basic__compare_exchange_weak(void)
{
    c89atomic_test__basic_compare_exchange_weak_n(8,  123);
    c89atomic_test__basic_compare_exchange_weak_n(16, 1234);
    c89atomic_test__basic_compare_exchange_weak_n(32, 123456);
    c89atomic_test__basic_compare_exchange_weak_n(64, C89ATOMIC_ULL(123456789012));
    printf("\n");
}


#define c89atomic_test__basic_fetch_add_explicit(sizeInBits, src, order) \
{ \
    printf("    %-*s", PRINT_WIDTH, c89atomic_memory_order_to_string(order)); \
    { \
        c89atomic_uint##sizeInBits a = OLD_VAL; \
        c89atomic_uint##sizeInBits b = a; \
        c89atomic_uint##sizeInBits c = src; \
        c89atomic_uint##sizeInBits r = c89atomic_fetch_add_explicit_##sizeInBits(&a, c, order); \
        if (r == b && a == (b + c)) { \
            c89atomic_test_passed(); \
        } else { \
            c89atomic_test_failed(); \
        } \
    } \
}

#define c89atomic_test__basic_fetch_add_n(sizeInBits, src) \
{ \
    printf("c89atomic_fetch_add_%d():\n", sizeInBits); \
    c89atomic_test__basic_fetch_add_explicit(sizeInBits, src, c89atomic_memory_order_relaxed); \
    c89atomic_test__basic_fetch_add_explicit(sizeInBits, src, c89atomic_memory_order_consume); \
    c89atomic_test__basic_fetch_add_explicit(sizeInBits, src, c89atomic_memory_order_acquire); \
    c89atomic_test__basic_fetch_add_explicit(sizeInBits, src, c89atomic_memory_order_release); \
    c89atomic_test__basic_fetch_add_explicit(sizeInBits, src, c89atomic_memory_order_acq_rel); \
    c89atomic_test__basic_fetch_add_explicit(sizeInBits, src, c89atomic_memory_order_seq_cst); \
}

void c89atomic_test__basic__fetch_add(void)
{
    c89atomic_test__basic_fetch_add_n(8,  123);
    c89atomic_test__basic_fetch_add_n(16, 1234);
    c89atomic_test__basic_fetch_add_n(32, 123456);
    c89atomic_test__basic_fetch_add_n(64, C89ATOMIC_ULL(123456789012));
    printf("\n");
}


#define c89atomic_test__basic_fetch_sub_explicit(sizeInBits, src, order) \
{ \
    printf("    %-*s", PRINT_WIDTH, c89atomic_memory_order_to_string(order)); \
    { \
        c89atomic_uint##sizeInBits a = OLD_VAL; \
        c89atomic_uint##sizeInBits b = a; \
        c89atomic_uint##sizeInBits c = src; \
        c89atomic_uint##sizeInBits r = c89atomic_fetch_sub_explicit_##sizeInBits(&a, c, order); \
        if (r == b && a == (c89atomic_uint##sizeInBits)(b - c)) { \
            c89atomic_test_passed(); \
        } else { \
            c89atomic_test_failed(); \
        } \
    } \
}

#define c89atomic_test__basic_fetch_sub_n(sizeInBits, src) \
{ \
    printf("c89atomic_fetch_sub_%d():\n", sizeInBits); \
    c89atomic_test__basic_fetch_sub_explicit(sizeInBits, src, c89atomic_memory_order_relaxed); \
    c89atomic_test__basic_fetch_sub_explicit(sizeInBits, src, c89atomic_memory_order_consume); \
    c89atomic_test__basic_fetch_sub_explicit(sizeInBits, src, c89atomic_memory_order_acquire); \
    c89atomic_test__basic_fetch_sub_explicit(sizeInBits, src, c89atomic_memory_order_release); \
    c89atomic_test__basic_fetch_sub_explicit(sizeInBits, src, c89atomic_memory_order_acq_rel); \
    c89atomic_test__basic_fetch_sub_explicit(sizeInBits, src, c89atomic_memory_order_seq_cst); \
}

void c89atomic_test__basic__fetch_sub(void)
{
    c89atomic_test__basic_fetch_sub_n(8,  123);
    c89atomic_test__basic_fetch_sub_n(16, 1234);
    c89atomic_test__basic_fetch_sub_n(32, 123456);
    c89atomic_test__basic_fetch_sub_n(64, C89ATOMIC_ULL(123456789012));
    c89atomic_test__basic_fetch_sub_n(8,  0x80U);
    c89atomic_test__basic_fetch_sub_n(16, 0x8000U);
    c89atomic_test__basic_fetch_sub_n(32, 0x80000000UL);
    c89atomic_test__basic_fetch_sub_n(64, C89ATOMIC_ULL(0x8000000000000000));
    printf("\n");
}


#define c89atomic_test__basic_fetch_or_explicit(sizeInBits, src, order) \
{ \
    printf("    %-*s", PRINT_WIDTH, c89atomic_memory_order_to_string(order)); \
    { \
        c89atomic_uint##sizeInBits a = OLD_VAL; \
        c89atomic_uint##sizeInBits b = a; \
        c89atomic_uint##sizeInBits c = src; \
        c89atomic_uint##sizeInBits r = c89atomic_fetch_or_explicit_##sizeInBits(&a, c, order); \
        if (r == b && a == (c89atomic_uint##sizeInBits)(b | c)) { \
            c89atomic_test_passed(); \
        } else { \
            c89atomic_test_failed(); \
        } \
    } \
}

#define c89atomic_test__basic_fetch_or_n(sizeInBits, src) \
{ \
    printf("c89atomic_fetch_or_%d():\n", sizeInBits); \
    c89atomic_test__basic_fetch_or_explicit(sizeInBits, src, c89atomic_memory_order_relaxed); \
    c89atomic_test__basic_fetch_or_explicit(sizeInBits, src, c89atomic_memory_order_consume); \
    c89atomic_test__basic_fetch_or_explicit(sizeInBits, src, c89atomic_memory_order_acquire); \
    c89atomic_test__basic_fetch_or_explicit(sizeInBits, src, c89atomic_memory_order_release); \
    c89atomic_test__basic_fetch_or_explicit(sizeInBits, src, c89atomic_memory_order_acq_rel); \
    c89atomic_test__basic_fetch_or_explicit(sizeInBits, src, c89atomic_memory_order_seq_cst); \
}

void c89atomic_test__basic__fetch_or(void)
{
    c89atomic_test__basic_fetch_or_n(8,  123);
    c89atomic_test__basic_fetch_or_n(16, 1234);
    c89atomic_test__basic_fetch_or_n(32, 123456);
    c89atomic_test__basic_fetch_or_n(64, C89ATOMIC_ULL(123456789012));
    printf("\n");
}


#define c89atomic_test__basic_fetch_xor_explicit(sizeInBits, src, order) \
{ \
    printf("    %-*s", PRINT_WIDTH, c89atomic_memory_order_to_string(order)); \
    { \
        c89atomic_uint##sizeInBits a = OLD_VAL; \
        c89atomic_uint##sizeInBits b = a; \
        c89atomic_uint##sizeInBits c = src; \
        c89atomic_uint##sizeInBits r = c89atomic_fetch_xor_explicit_##sizeInBits(&a, c, order); \
        if (r == b && a == (c89atomic_uint##sizeInBits)(b ^ c)) { \
            c89atomic_test_passed(); \
        } else { \
            c89atomic_test_failed(); \
        } \
    } \
}

#define c89atomic_test__basic_fetch_xor_n(sizeInBits, src) \
{ \
    printf("c89atomic_fetch_xor_%d():\n", sizeInBits); \
    c89atomic_test__basic_fetch_xor_explicit(sizeInBits, src, c89atomic_memory_order_relaxed); \
    c89atomic_test__basic_fetch_xor_explicit(sizeInBits, src, c89atomic_memory_order_consume); \
    c89atomic_test__basic_fetch_xor_explicit(sizeInBits, src, c89atomic_memory_order_acquire); \
    c89atomic_test__basic_fetch_xor_explicit(sizeInBits, src, c89atomic_memory_order_release); \
    c89atomic_test__basic_fetch_xor_explicit(sizeInBits, src, c89atomic_memory_order_acq_rel); \
    c89atomic_test__basic_fetch_xor_explicit(sizeInBits, src, c89atomic_memory_order_seq_cst); \
}

void c89atomic_test__basic__fetch_xor(void)
{
    c89atomic_test__basic_fetch_xor_n(8,  123);
    c89atomic_test__basic_fetch_xor_n(16, 1234);
    c89atomic_test__basic_fetch_xor_n(32, 123456);
    c89atomic_test__basic_fetch_xor_n(64, C89ATOMIC_ULL(123456789012));
    printf("\n");
}


#define c89atomic_test__basic_fetch_and_explicit(sizeInBits, src, order) \
{ \
    printf("    %-*s", PRINT_WIDTH, c89atomic_memory_order_to_string(order)); \
    { \
        c89atomic_uint##sizeInBits a = OLD_VAL; \
        c89atomic_uint##sizeInBits b = a; \
        c89atomic_uint##sizeInBits c = src; \
        c89atomic_uint##sizeInBits r = c89atomic_fetch_and_explicit_##sizeInBits(&a, c, order); \
        if (r == b && a == (c89atomic_uint##sizeInBits)(b & c)) { \
            c89atomic_test_passed(); \
        } else { \
            c89atomic_test_failed(); \
        } \
    } \
}

#define c89atomic_test__basic_fetch_and_n(sizeInBits, src) \
{ \
    printf("c89atomic_fetch_and_%d():\n", sizeInBits); \
    c89atomic_test__basic_fetch_and_explicit(sizeInBits, src, c89atomic_memory_order_relaxed); \
    c89atomic_test__basic_fetch_and_explicit(sizeInBits, src, c89atomic_memory_order_consume); \
    c89atomic_test__basic_fetch_and_explicit(sizeInBits, src, c89atomic_memory_order_acquire); \
    c89atomic_test__basic_fetch_and_explicit(sizeInBits, src, c89atomic_memory_order_release); \
    c89atomic_test__basic_fetch_and_explicit(sizeInBits, src, c89atomic_memory_order_acq_rel); \
    c89atomic_test__basic_fetch_and_explicit(sizeInBits, src, c89atomic_memory_order_seq_cst); \
}

void c89atomic_test__basic__fetch_and(void)
{
    c89atomic_test__basic_fetch_and_n(8,  123);
    c89atomic_test__basic_fetch_and_n(16, 1234);
    c89atomic_test__basic_fetch_and_n(32, 123456);
    c89atomic_test__basic_fetch_and_n(64, C89ATOMIC_ULL(123456789012));
    printf("\n");
}


#define c89atomic_test__basic_compare_and_swap_explicit(sizeInBits, src) \
{ \
    printf("c89atomic_compare_and_swap_%d()             ", sizeInBits); printf("%*s", (int)(sizeInBits == 8), ""); \
    { \
        c89atomic_uint##sizeInBits a = OLD_VAL; \
        c89atomic_uint##sizeInBits b = a; \
        c89atomic_uint##sizeInBits c = src; \
        c89atomic_uint##sizeInBits r = c89atomic_compare_and_swap_##sizeInBits(&a, b, c); \
        if (a == c && r == b) { \
            /* Negative case. Expecting a to remain unchanged and the result to not be equal to the expected value. */ \
            a = OLD_VAL; \
            b = (c89atomic_uint##sizeInBits)(a + 1); \
            r = c89atomic_compare_and_swap_##sizeInBits(&a, b, c); \
            if (a == OLD_VAL && r != b) { \
                c89atomic_test_passed(); \
            } else { \
                c89atomic_test_failed(); \
            } \
        } else { \
            c89atomic_test_failed(); \
        } \
    } \
}

void c89atomic_test__basic__compare_and_swap(void)
{
    c89atomic_test__basic_compare_and_swap_explicit(8,  123);
    c89atomic_test__basic_compare_and_swap_explicit(16, 1234);
    c89atomic_test__basic_compare_and_swap_explicit(32, 123456);
    c89atomic_test__basic_compare_and_swap_explicit(64, C89ATOMIC_ULL(123456789012));
    printf("\n");
}


#define c89atomic_test__basic_fetch_float_explicit(typeName, suffix, operation, initialValue, operand, expectedValue, order) \
{ \
    typeName dst = initialValue; \
    typeName oldValue; \
    printf("    %-*s", PRINT_WIDTH, c89atomic_memory_order_to_string(order)); \
    oldValue = c89atomic_fetch_##operation##_explicit_##suffix(&dst, operand, order); \
    if (oldValue == initialValue && dst == expectedValue) { \
        c89atomic_test_passed(); \
    } else { \
        c89atomic_test_failed(); \
    } \
}

#define c89atomic_test__basic_fetch_float(typeName, suffix, operation, initialValue, operand, expectedValue) \
{ \
    printf("c89atomic_fetch_" #operation "_" #suffix "():\n"); \
    c89atomic_test__basic_fetch_float_explicit(typeName, suffix, operation, initialValue, operand, expectedValue, c89atomic_memory_order_relaxed); \
    c89atomic_test__basic_fetch_float_explicit(typeName, suffix, operation, initialValue, operand, expectedValue, c89atomic_memory_order_consume); \
    c89atomic_test__basic_fetch_float_explicit(typeName, suffix, operation, initialValue, operand, expectedValue, c89atomic_memory_order_acquire); \
    c89atomic_test__basic_fetch_float_explicit(typeName, suffix, operation, initialValue, operand, expectedValue, c89atomic_memory_order_release); \
    c89atomic_test__basic_fetch_float_explicit(typeName, suffix, operation, initialValue, operand, expectedValue, c89atomic_memory_order_acq_rel); \
    c89atomic_test__basic_fetch_float_explicit(typeName, suffix, operation, initialValue, operand, expectedValue, c89atomic_memory_order_seq_cst); \
}

void c89atomic_test__basic__fetch_float(void)
{
    c89atomic_test__basic_fetch_float(float,  f32, add, 1.25f, 2.5f, 3.75f);
    c89atomic_test__basic_fetch_float(double, f64, add, 1.25,  2.5,  3.75);
    c89atomic_test__basic_fetch_float(float,  f32, sub, 3.75f, 2.5f, 1.25f);
    c89atomic_test__basic_fetch_float(double, f64, sub, 3.75,  2.5,  1.25);
    printf("\n");
}


#define C89ATOMIC_CHECK_SIZEOF(type, size) \
{ \
    printf("sizeof(%s)%*.s== %d ", #type, 17 - (int)strlen(#type), "", size); \
    if (sizeof(type) != size) { \
        c89atomic_test_failed(); \
    } else { \
        c89atomic_test_passed(); \
    } \
}

static void c89atomic_test__basic__sizeof(void)
{
    C89ATOMIC_CHECK_SIZEOF(c89atomic_int8,   1);
    C89ATOMIC_CHECK_SIZEOF(c89atomic_uint8,  1);
    C89ATOMIC_CHECK_SIZEOF(c89atomic_int16,  2);
    C89ATOMIC_CHECK_SIZEOF(c89atomic_uint16, 2);
    C89ATOMIC_CHECK_SIZEOF(c89atomic_int32,  4);
    C89ATOMIC_CHECK_SIZEOF(c89atomic_uint32, 4);
    C89ATOMIC_CHECK_SIZEOF(c89atomic_int64,  8);
    C89ATOMIC_CHECK_SIZEOF(c89atomic_uint64, 8);
    printf("\n");
}


/* Data structure for the ring buffer producer thread test. */
typedef struct
{
    c89atomic_ring_buffer* pRingBuffer;
    c89atomic_uint32 totalToProduce;
    c89atomic_uint32 produced;
} c89atomic_ring_buffer_producer_data;

static int c89atomic_ring_buffer_producer_thread(void* arg)
{
    c89atomic_ring_buffer_producer_data* pData = (c89atomic_ring_buffer_producer_data*)arg;

    while (pData->produced < pData->totalToProduce) {
        void* pMapped;
        size_t mapped;

        mapped = 5;
        mapped = c89atomic_ring_buffer_map_produce(pData->pRingBuffer, mapped, &pMapped);
        if (mapped > 0 && pMapped != NULL) {
            size_t i;

            for (i = 0; i < mapped; i += 1) {
                ((c89atomic_uint32*)pMapped)[i] = pData->produced;
                pData->produced += 1;
            }

            c89atomic_ring_buffer_unmap_produce(pData->pRingBuffer, mapped);
        } else {
            c89thrd_yield();
        }
    }
    return 0;
}

static void c89atomic_test__ring_buffer(void)
{
    c89atomic_ring_buffer rb;
    c89atomic_uint32 capacity = 16;
    c89atomic_uint32 stride = sizeof(c89atomic_uint32);
    unsigned char buffer[16 * sizeof(c89atomic_uint32) * 2];  /* Needs to be 2x capacity*stride for non-mirrored buffers. */
    void* pMappedBuffer;
    size_t mappedCount;

    printf("Ring Buffer:\n");

    c89atomic_ring_buffer_init(capacity, stride, 0, buffer, &rb);

    /* Test that the producer cannot produce more than the capacity. */
    printf("    %-*s", PRINT_WIDTH, "Producer cannot exceed capacity");
    {
        /* Try to map more elements than the capacity allows. */
        mappedCount = c89atomic_ring_buffer_map_produce(&rb, capacity + 10, &pMappedBuffer);
        if (mappedCount == capacity && pMappedBuffer != NULL) {
            c89atomic_test_passed();
        } else {
            c89atomic_test_failed();
        }

        /* Don't commit - we're just testing the clamping behavior. */
    }

    /* Test that the consumer cannot consume more than bytes available. */
    printf("    %-*s", PRINT_WIDTH, "Consumer cannot exceed available");
    {
        /* The buffer is empty at this point, so trying to consume anything should return 0. */
        mappedCount = c89atomic_ring_buffer_map_consume(&rb, 10, &pMappedBuffer);
        if (mappedCount == 0) {
            /* Now let's produce some data and try to consume more than available. */
            mappedCount = c89atomic_ring_buffer_map_produce(&rb, 5, &pMappedBuffer);
            if (mappedCount == 5 && pMappedBuffer != NULL) {
                c89atomic_ring_buffer_unmap_produce(&rb, 5);

                /* Now try to consume more than available (5 elements). */
                mappedCount = c89atomic_ring_buffer_map_consume(&rb, 10, &pMappedBuffer);
                if (mappedCount == 5 && pMappedBuffer != NULL) {
                    c89atomic_test_passed();
                } else {
                    c89atomic_test_failed();
                }
            } else {
                c89atomic_test_failed();
            }
        } else {
            c89atomic_test_failed();
        }
    }

    /* Test normal usage results in the correct data. */
    printf("    %-*s", PRINT_WIDTH, "Normal usage produces correct data");
    {
        /* Reset the ring buffer for this test. */
        c89atomic_ring_buffer_init(capacity, stride, 0, buffer, &rb);

        /* Produce some data. */
        mappedCount = c89atomic_ring_buffer_map_produce(&rb, 4, &pMappedBuffer);
        if (mappedCount == 4 && pMappedBuffer != NULL) {
            c89atomic_uint32* pData = (c89atomic_uint32*)pMappedBuffer;
            pData[0] = 100;
            pData[1] = 200;
            pData[2] = 300;
            pData[3] = 400;
            c89atomic_ring_buffer_unmap_produce(&rb, 4);

            /* Consume and verify the data. */
            mappedCount = c89atomic_ring_buffer_map_consume(&rb, 4, &pMappedBuffer);
            if (mappedCount == 4 && pMappedBuffer != NULL) {
                c89atomic_uint32* pConsumed = (c89atomic_uint32*)pMappedBuffer;
                if (pConsumed[0] == 100 && pConsumed[1] == 200 && pConsumed[2] == 300 && pConsumed[3] == 400) {
                    c89atomic_ring_buffer_unmap_consume(&rb, 4);
                    c89atomic_test_passed();
                } else {
                    c89atomic_test_failed();
                }
            } else {
                c89atomic_test_failed();
            }
        } else {
            c89atomic_test_failed();
        }
    }

    /* Test mismatched production and consumption counts over multiple ring loops. */
    printf("    %-*s", PRINT_WIDTH, "Mismatched produce/consume over loops");
    {
        c89atomic_uint32 i;
        c89atomic_uint32 nextProduceValue = 0;
        c89atomic_uint32 nextConsumeValue = 0;
        int passed = 1;

        /* Reset the ring buffer for this test. */
        c89atomic_ring_buffer_init(capacity, stride, 0, buffer, &rb);

        /*
        Loop multiple times around the ring buffer. Produce in batches of 5, consume in batches of 3.
        This tests the wrap-around logic with mismatched counts.
        */
        for (i = 0; i < 50 && passed; i += 1) {
            mappedCount = c89atomic_ring_buffer_map_produce(&rb, 5, &pMappedBuffer);
            if (mappedCount > 0 && pMappedBuffer != NULL) {
                c89atomic_uint32 j;
                c89atomic_uint32* pData = (c89atomic_uint32*)pMappedBuffer;

                for (j = 0; j < (c89atomic_uint32)mappedCount; j += 1) {
                    pData[j] = nextProduceValue;
                    nextProduceValue += 1;
                }

                c89atomic_ring_buffer_unmap_produce(&rb, mappedCount);
            }

            /* Consume 3 elements and verify. */
            mappedCount = c89atomic_ring_buffer_map_consume(&rb, 3, &pMappedBuffer);
            if (mappedCount > 0 && pMappedBuffer != NULL) {
                c89atomic_uint32 j;
                c89atomic_uint32* pConsumed = (c89atomic_uint32*)pMappedBuffer;

                for (j = 0; j < (c89atomic_uint32)mappedCount; j += 1) {
                    if (pConsumed[j] != nextConsumeValue) {
                        passed = 0;
                        break;
                    }

                    nextConsumeValue += 1;
                }

                c89atomic_ring_buffer_unmap_consume(&rb, mappedCount);
            }
        }

        /* Drain remaining elements. */
        while (passed) {
            mappedCount = c89atomic_ring_buffer_map_consume(&rb, capacity, &pMappedBuffer);
            if (mappedCount == 0) {
                break;
            }

            if (pMappedBuffer != NULL) {
                c89atomic_uint32 j;
                c89atomic_uint32* pConsumed = (c89atomic_uint32*)pMappedBuffer;

                for (j = 0; j < (c89atomic_uint32)mappedCount; j += 1) {
                    if (pConsumed[j] != nextConsumeValue) {
                        passed = 0;
                        break;
                    }

                    nextConsumeValue += 1;
                }

                c89atomic_ring_buffer_unmap_consume(&rb, mappedCount);
            }
        }

        if (passed) {
            c89atomic_test_passed();
        } else {
            c89atomic_test_failed();
        }
    }

    /* Check for thread safety with the producer being on a separate thread. Confirm the data is correct. */
    printf("    %-*s", PRINT_WIDTH, "Thread safety (producer on thread)");
    {
        c89thrd_t producerThread;
        c89atomic_uint32 expectedValue = 0;
        c89atomic_uint32 totalProduced = 100000;
        c89atomic_uint32 consumed = 0;
        int passed = 1;
        c89atomic_ring_buffer_producer_data producerData;

        /* Reset the ring buffer for this test. */
        c89atomic_ring_buffer_init(capacity, stride, 0, buffer, &rb);

        producerData.pRingBuffer = &rb;
        producerData.totalToProduce = totalProduced;
        producerData.produced = 0;

        /* Create producer thread. */
        if (c89thrd_create(&producerThread, c89atomic_ring_buffer_producer_thread, &producerData) != c89thrd_success) {
            c89atomic_test_failed();
        } else {
            /* Consumer loop on main thread. */
            while (consumed < totalProduced && passed) {
                mappedCount = c89atomic_ring_buffer_map_consume(&rb, 5, &pMappedBuffer);
                if (mappedCount > 0 && pMappedBuffer != NULL) {
                    c89atomic_uint32 j;

                    for (j = 0; j < mappedCount; j += 1) {
                        if (((c89atomic_uint32*)pMappedBuffer)[j] != expectedValue) {
                            passed = 0;
                            break;
                        }

                        expectedValue += 1;
                        consumed += 1;
                    }

                    c89atomic_ring_buffer_unmap_consume(&rb, mappedCount);
                } else {
                    c89thrd_yield();
                }
            }

            c89thrd_join(producerThread, NULL);

            if (passed) {
                c89atomic_test_passed();
            } else {
                c89atomic_test_failed();
            }
        }
    }

    printf("\n");
}


int main(int argc, char** argv)
{
    enable_colored_output();

    /* The size of basic types must be valid. If not, the architecture/compiler/platform is not supported. */
    c89atomic_test__basic__sizeof();
    if (g_ErrorCount > 0) {
        printf("Tests cannot continue because the size of one or more basic types are not valid.\n");
        return 1;
    }

    c89atomic_test__basic__flag_test_and_set();
    c89atomic_test__basic__flag_clear();
    c89atomic_test__basic__flag_load();
    c89atomic_test__basic__load();
    c89atomic_test__basic__store();
    c89atomic_test__basic__exchange();
    c89atomic_test__basic__compare_exchange_strong();
    c89atomic_test__basic__compare_exchange_weak();
    c89atomic_test__basic__fetch_add();
    c89atomic_test__basic__fetch_sub();
    c89atomic_test__basic__fetch_or();
    c89atomic_test__basic__fetch_xor();
    c89atomic_test__basic__fetch_and();
    c89atomic_test__basic__compare_and_swap();
    c89atomic_test__basic__fetch_float();

    printf("c89atomic_is_lock_free_8  = %s\n", c89atomic_is_lock_free_8(NULL)  ? "\033[32mTRUE\033[0m" : "\033[31mFALSE\033[0m");
    printf("c89atomic_is_lock_free_16 = %s\n", c89atomic_is_lock_free_16(NULL) ? "\033[32mTRUE\033[0m" : "\033[31mFALSE\033[0m");
    printf("c89atomic_is_lock_free_32 = %s\n", c89atomic_is_lock_free_32(NULL) ? "\033[32mTRUE\033[0m" : "\033[31mFALSE\033[0m");
    printf("c89atomic_is_lock_free_64 = %s\n", c89atomic_is_lock_free_64(NULL) ? "\033[32mTRUE\033[0m" : "\033[31mFALSE\033[0m");

    /* Putting these functions here for testing that they compile. */
    c89atomic_thread_fence(c89atomic_memory_order_seq_cst);
    c89atomic_signal_fence(c89atomic_memory_order_seq_cst);

    /* Testing cases where the return value is not used. */
    {
        void* dst = NULL;
        void* src = NULL;
        void* expected = NULL;

        c89atomic_is_lock_free_ptr(&dst);
        c89atomic_load_explicit_ptr(&dst, c89atomic_memory_order_relaxed);
        c89atomic_store_explicit_ptr(&dst, src, c89atomic_memory_order_relaxed);
        c89atomic_exchange_explicit_ptr(&dst, src, c89atomic_memory_order_relaxed);
        c89atomic_compare_exchange_strong_explicit_ptr(&dst, &expected, src, c89atomic_memory_order_relaxed, c89atomic_memory_order_relaxed);
        c89atomic_compare_exchange_weak_explicit_ptr(&dst, &expected, src, c89atomic_memory_order_relaxed, c89atomic_memory_order_relaxed);
        c89atomic_compare_and_swap_ptr(&dst, expected, src);
        c89atomic_exchange_ptr(&dst, src);
        c89atomic_compare_exchange_strong_ptr(&dst, &dst, src);
    }

    {
        c89atomic_uint64 dst = 0;
        c89atomic_uint64 src = 1;
        c89atomic_exchange_64(&dst, src);
    }

    /* Testing that some basic integer versions are working without compilation errors. */
    {
        int dst = 0;
        int src = 1;
        int res = c89atomic_exchange_i32(&dst, src);
        (void)res;
    }

    /* Basic floating point tests. */
    {
        float dst = 1.0f;
        float src = 2.0f;
        float res = c89atomic_exchange_f32(&dst, src);
        (void)res;

        res = c89atomic_load_f32(&dst);
        (void)res;
    }

    {
        double dst = 1.0f;
        double src = 2.0f;
        double res = c89atomic_exchange_f64(&dst, src);
        (void)res;

        res = c89atomic_load_f64(&dst);
        (void)res;
    }


    /* Basic deque tests. Not currently testing for multi-threaded correctness. */
    {
        c89atomic_deque_result result;
        c89atomic_deque deque;
        void* pValue = (void*)123456;

        c89atomic_deque_init(&deque);

        /* First thing to test is to take from the tail while the deque is empty. Want to test for wrap around bugs due to 1 being subtracted from 0. */
        printf("\n");
        printf("Deque Take Tail (Empty): ");
        result = c89atomic_deque_take_tail(&deque, &pValue);
        if (result == C89ATOMIC_DEQUE_NO_DATA_AVAILABLE) {
            c89atomic_test_passed();
        } else {
            c89atomic_test_failed();
        }

        printf("Deque Take Head (Empty): ");
        result = c89atomic_deque_take_head(&deque, &pValue);
        if (result == C89ATOMIC_DEQUE_NO_DATA_AVAILABLE) {
            c89atomic_test_passed();
        } else {
            c89atomic_test_failed();
        }

        printf("Deque Push Tail:         ");
        result = c89atomic_deque_push_tail(&deque, (void*)1);
        if (result == C89ATOMIC_DEQUE_SUCCESS) {
            result = c89atomic_deque_push_tail(&deque, (void*)2);
            if (result == C89ATOMIC_DEQUE_SUCCESS) {
                result = c89atomic_deque_push_tail(&deque, (void*)3);
                if (result == C89ATOMIC_DEQUE_SUCCESS) {
                    c89atomic_test_passed();
                } else {
                    c89atomic_test_failed();
                }
            } else {
                c89atomic_test_failed();
            }
        } else {
            c89atomic_test_failed();
        }
        

        /* Take from the tail. Expecting "3". */
        printf("Deque Take Tail:         ");
        result = c89atomic_deque_take_tail(&deque, &pValue);
        if (result == C89ATOMIC_DEQUE_SUCCESS && pValue == (void*)3) {
            c89atomic_test_passed();
        } else {
            c89atomic_test_failed();
        }

        /* Steal from the head. Expecting "1". */
        printf("Deque Take Head:         ");
        result = c89atomic_deque_take_head(&deque, &pValue);
        if (result == C89ATOMIC_DEQUE_SUCCESS && pValue == (void*)1) {
            c89atomic_test_passed();
        } else {
            c89atomic_test_failed();
        }

        /* Take last item. */
        printf("Deque Take Tail (Last):  ");
        result = c89atomic_deque_take_tail(&deque, &pValue);
        if (result == C89ATOMIC_DEQUE_SUCCESS && pValue == (void*)2) {
            c89atomic_test_passed();
        } else {
            c89atomic_test_failed();
        }

        /* Now the deque should be empty. */
        printf("Deque Empty:             ");
        if (deque.head == deque.tail) {
            c89atomic_test_passed();
        } else {
            c89atomic_test_failed();
        }

        /* Now we're going to take the last item from the head. We'll need to push a fresh item. */
        printf("Deque Take Head (Last):  ");
        result = c89atomic_deque_push_tail(&deque, (void*)4);
        if (result == C89ATOMIC_DEQUE_SUCCESS) {
            result = c89atomic_deque_take_head(&deque, &pValue);
            if (result == C89ATOMIC_DEQUE_SUCCESS && pValue == (void*)4) {
                c89atomic_test_passed();
            } else {
                c89atomic_test_failed();
            }
        } else {
            c89atomic_test_failed();
        }

        printf("Deque Empty:             ");
        if (deque.head == deque.tail) {
            c89atomic_test_passed();
        } else {
            c89atomic_test_failed();
        }
    }


    /* Basic bitmap allocator test. */
    {
        c89atomic_bitmap_allocator_result result;
        c89atomic_uint32 bitmap[2];
        c89atomic_bitmap_allocator allocator;
        size_t i = 0;
        size_t allocIndex = 1234;
        c89atomic_bool success = 1;

        c89atomic_bitmap_allocator_init(bitmap, sizeof(bitmap) * 8, &allocator);

        printf("\n");
        printf("Bitmap Allocator Alloc:  ");
        for (i = 0; i < sizeof(bitmap) * 8; i += 1) {
            result = c89atomic_bitmap_allocator_alloc(&allocator, &allocIndex);
            if (result != C89ATOMIC_BITMAP_ALLOCATOR_SUCCESS) {
                c89atomic_test_failed();
                success = 0;
                break;
            }

            if (allocIndex != i) {
                c89atomic_test_failed();
                success = 0;
                break;
            }
        }

        if (success) {
            c89atomic_test_passed();
        }

        printf("Bitmap Allocator No Mem: ");
        result = c89atomic_bitmap_allocator_alloc(&allocator, &allocIndex);
        if (result == C89ATOMIC_BITMAP_ALLOCATOR_OUT_OF_MEMORY) {
            c89atomic_test_passed();
        } else {
            c89atomic_test_failed();
        }

        printf("Bitmap Allocator Free:   ");
        c89atomic_bitmap_allocator_free(&allocator, 34);
        result = c89atomic_bitmap_allocator_alloc(&allocator, &allocIndex);
        if (result == C89ATOMIC_BITMAP_ALLOCATOR_SUCCESS && allocIndex == 34) {
            c89atomic_test_passed();
        } else {
            c89atomic_test_failed();
        }

        printf("Bitmap Allocator Skip:   ");
        c89atomic_bitmap_allocator_free(&allocator, 34);
        c89atomic_bitmap_allocator_free(&allocator, 36);
        result = c89atomic_bitmap_allocator_alloc(&allocator, &allocIndex);
        if (result == C89ATOMIC_BITMAP_ALLOCATOR_SUCCESS && allocIndex == 36) {
            c89atomic_test_passed();
        } else {
            c89atomic_test_failed();
        }

        printf("Bitmap Allocator Wrap:   ");
        result = c89atomic_bitmap_allocator_alloc(&allocator, &allocIndex);
        if (result == C89ATOMIC_BITMAP_ALLOCATOR_SUCCESS && allocIndex == 34) {
            c89atomic_test_passed();
        } else {
            c89atomic_test_failed();
        }

        printf("Bitmap Allocator Cursor: ");
        c89atomic_bitmap_allocator_init(bitmap, sizeof(bitmap) * 8, &allocator);
        success = 1;
        for (i = 0; i <= sizeof(bitmap) * 8; i += 1) {
            result = c89atomic_bitmap_allocator_alloc(&allocator, &allocIndex);
            if (result != C89ATOMIC_BITMAP_ALLOCATOR_SUCCESS || allocIndex != i % (sizeof(bitmap) * 8)) {
                success = 0;
                break;
            }

            c89atomic_bitmap_allocator_free(&allocator, allocIndex);
        }

        if (success) {
            c89atomic_test_passed();
        } else {
            c89atomic_test_failed();
        }
    }


    /* Ring buffer tests. */
    printf("\n");
    c89atomic_test__ring_buffer();


    (void)argc;
    (void)argv;

    printf("\n");

    printf("Compiler: ");
    #if defined(__clang__)
        printf("Clang %d.%d\n", __clang_major__, __clang_minor__);
    #elif defined(__GNUC__)
        printf("GCC %d.%d\n", __GNUC__, __GNUC_MINOR__);
    #elif defined(_MSC_VER)
        printf("MSVC %d\n", _MSC_VER);
    #elif defined(__TINYC__)
        printf("TinyCC %d\n", __TINYC__);
    #elif defined(__WATCOMC__)
        printf("Watcom %d.%d\n", __WATCOMC__ / 100, (__WATCOMC__ - (__WATCOMC__ / 100)) / 10);
    #elif defined(__DMC__)
        printf("Digital Mars %d\n", __DMC__);
    #elif defined(__BORLANDC__)
        printf("Borland C++ %d\n", __BORLANDC__);
    #elif defined(__chibicc__)
        printf("chibicc %d\n", __chibicc__);
    #else
        printf("Unknown\n");
    #endif

    printf("Architecture: ");
    #if defined(C89ATOMIC_X64)
        printf("x64\n");
    #endif
    #if defined(C89ATOMIC_X86)
        printf("x86");
        #if defined(__GNUC__)
            #if !defined(__i486__)
                printf(" (i386)\n");
            #elif !defined(__i586__)
                printf(" (i486)\n");
            #elif !defined(__i686__)
                printf(" (i586+)\n");
            #else
                printf("\n");
            #endif
        #elif defined(_M_IX86)
            #if _M_IX86 == 300
                printf(" (i386)\n");
            #elif _M_IX86 == 400
                printf(" (i486)\n");
            #elif _M_IX86 >= 500
                printf(" (i586+)\n");
            #else
                printf("\n");
            #endif
        #else
            printf("\n");
        #endif
    #endif
    #if defined(C89ATOMIC_ARM64)
        printf("ARM64\n");
    #endif
    #if defined(C89ATOMIC_ARM32)
        printf("ARM32\n");
    #endif
    #if defined(C89ATOMIC_PPC64)
        printf("PowerPC64\n");
    #endif
    #if defined(C89ATOMIC_PPC32)
        printf("PowerPC\n");
    #endif

    printf("Code Path: ");
    #if defined(C89ATOMIC_MODERN_GCC)
        printf("GCC __atomic* intrinsics\n");
    #elif defined(C89ATOMIC_LEGACY_GCC)
        printf("GCC __sync* intrinsics\n");
    #elif defined(C89ATOMIC_LEGACY_GCC_ASM)
        printf("GCC inlined assembly\n");
    #elif defined(C89ATOMIC_MODERN_MSVC)
        printf("MSVC _Interlocked* intrinsics\n");
    #elif defined(C89ATOMIC_LEGACY_MSVC)
        printf("MSVC _Interlocked* intrinsics (no lock-free 8/16 bit)\n");
    #elif defined(C89ATOMIC_LEGACY_MSVC_ASM)
        printf("MSVC inlined assembly\n");
    #elif defined(C89ATOMIC_CHIBICC)
        printf("chibicc\n");
    #endif

    if (g_ErrorCount > 0) {
        printf("\033[31m%d test(s) failed.\033[0m\n", g_ErrorCount);
        return 1;
    } else {
        /*printf("\033[32mAll tests passed.\033[0m\n");*/
        return 0;
    }
}

#if defined(__clang__) || (defined(__GNUC__) && (__GNUC__ > 4 || (__GNUC__ == 4 && __GNUC_MINOR__ >= 6)))
    #pragma GCC diagnostic pop /* -Wlong-long */
#endif
