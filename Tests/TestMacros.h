#pragma once

#include <cmath>
#include <cstdlib>
#include <iostream>

// Release-safe verification macros (never compiled out by NDEBUG)
namespace PocketPilotTest {

inline int& failureCount()
{
    static int count = 0;
    return count;
}

inline void recordFailure(const char* file, int line, const char* expr)
{
    ++failureCount();
    std::cerr << "[FAIL] " << file << ":" << line << " — Condition failed: " << expr << std::endl;
}

inline void recordNearFailure(const char* file, int line, const char* actualExpr, double actual, double expected, double tol)
{
    ++failureCount();
    std::cerr << "[FAIL] " << file << ":" << line << " — " << actualExpr
              << " = " << actual << ", expected " << expected
              << " (diff = " << std::abs(actual - expected) << ", tol = " << tol << ")" << std::endl;
}

template <typename T1, typename T2>
inline void recordEqFailure(const char* file, int line, const char* lhsExpr, const T1& lhs, const T2& rhs)
{
    ++failureCount();
    std::cerr << "[FAIL] " << file << ":" << line << " — " << lhsExpr
              << " = " << lhs << ", expected " << rhs << std::endl;
}

} // namespace PocketPilotTest

#define PP_VERIFY(cond) \
    do { \
        if (!(cond)) { \
            ::PocketPilotTest::recordFailure(__FILE__, __LINE__, #cond); \
        } \
    } while (false)

#define PP_VERIFY_NEAR(actual, expected, tol) \
    do { \
        const double _pp_act = static_cast<double>(actual); \
        const double _pp_exp = static_cast<double>(expected); \
        const double _pp_tol = static_cast<double>(tol); \
        if (!std::isfinite(_pp_act) || std::abs(_pp_act - _pp_exp) > _pp_tol) { \
            ::PocketPilotTest::recordNearFailure(__FILE__, __LINE__, #actual, _pp_act, _pp_exp, _pp_tol); \
        } \
    } while (false)

#define PP_VERIFY_EQ(lhs, rhs) \
    do { \
        const auto _pp_lhs = (lhs); \
        const auto _pp_rhs = (rhs); \
        if (!(_pp_lhs == _pp_rhs)) { \
            ::PocketPilotTest::recordEqFailure(__FILE__, __LINE__, #lhs, _pp_lhs, _pp_rhs); \
        } \
    } while (false)
