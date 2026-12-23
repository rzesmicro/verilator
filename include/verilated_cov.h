// -*- mode: C++; c-file-style: "cc-mode" -*-
//=============================================================================
//
// Code available from: https://verilator.org
//
// This program is free software; you can redistribute it and/or modify it
// under the terms of either the GNU Lesser General Public License Version 3
// or the Perl Artistic License Version 2.0.
// SPDX-FileCopyrightText: 2001-2026 Wilson Snyder
// SPDX-License-Identifier: LGPL-3.0-only OR Artistic-2.0
//
//=============================================================================
///
/// \file
/// \brief Verilated coverage analysis support header
///
/// This must be included in user wrapper code that wants to save coverage
/// data.
///
/// It declares the VerilatedCovContext::write() which writes the collected
/// coverage information.
///
//=============================================================================

#ifndef VERILATOR_VERILATED_COV_H_
#define VERILATOR_VERILATED_COV_H_

#include "verilatedos.h"

#include "verilated.h"

#include <iostream>
#include <sstream>
#include <string>

//=============================================================================
// $coverage_control values; negative coverage types are extensions.
// Must match VSvCov in src/V3PreShell.h.

#define VL_SV_COV_START 0
#define VL_SV_COV_STOP 1
#define VL_SV_COV_RESET 2
#define VL_SV_COV_CHECK 3
#define VL_SV_COV_MODULE 10
#define VL_SV_COV_HIER 11
#define VL_SV_COV_ASSERTION 20
#define VL_SV_COV_FSM_STATE 21
#define VL_SV_COV_STATEMENT 22
#define VL_SV_COV_TOGGLE 23
#define VL_SV_COV_LINE (-102)
#define VL_SV_COV_BRANCH (-104)
#define VL_SV_COV_CONDITION (-105)
#define VL_SV_COV_EXPRESSION (-106)
#define VL_SV_COV_EXPR (-106)
#define VL_SV_COV_FSM_TRANS (-107)
#define VL_SV_COV_ALL (-110)
#define VL_SV_COV_OVERFLOW (-2)
#define VL_SV_COV_ERROR (-1)
#define VL_SV_COV_NOCOV 0
#define VL_SV_COV_OK 1
#define VL_SV_COV_PARTIAL 2

class VerilatedCovImp;

using VerilatedCovWeightFunc = int32_t (*)(const void*);

//=============================================================================
//  VerilatedCovMetadata
/// Wrapper for coverage item parameters

struct VerilatedCovParameter final {
    const char* key{};
    const char* value{};
};

struct VerilatedCovMetadata final {
    const char* filename{};
    const char* lineno{};
    const char* column{};
    const char* hier{};
    const char* page{};
    const char* comment{};
    const char* linescov{};
    const char* fsmVar{};
    const char* fsmFrom{};
    const char* fsmTo{};
    const char* fsmTag{};

    std::array<VerilatedCovParameter, 12>
    parameters(const std::string& name, const std::string& fullhier,
               const std::string& commentWithIndex = "") const;
};

//=============================================================================
/// Insert an item for coverage analysis.
/// The first argument is a pointer to the count to be dumped.
/// The remaining arguments occur in pairs: A string key, and a value.
/// The value may be a string, or another type which will be auto-converted to a string.
///
/// Some typical keys:
///
///     filename        File the recording occurs in.  Defaults to __FILE__.
///     lineno          Line number the recording occurs in.  Defaults to __LINE__
///     column          Column number (or occurrence# for dup file/lines).  Defaults to undef.
///     hier            Hierarchical name.  Defaults to name()
///     type            Type of coverage.  Defaults to "user"
///                     Other types are 'block', 'fsm', 'toggle'.
///     comment         Description of the coverage event.  Should be set by the user.
///                     Comments for type==block: 'if', 'else', 'elsif', 'case'
///     thresh          Threshold to consider fully covered.
///                     If unspecified, downstream tools will determine it.
///     per_instance    If non-zero don't combine all hierarchies into one count
///
/// Example:
///
///     uint32_t m_cases[10];  // Storage for coverage data
///     constructor() {
///         // Initialize
///         for (int i = 0; i < 10; ++i) m_cases[i] = 0;
///         // Insert
///         for (int i = 0; i < 10; ++i) {
///             std::initializer_list<VerilatedCovParameter> parameters{
///                 {"hier", name()}, {"comment", "Coverage Case"}, {"i", std::to_string(i)}
///             };
///             VL_COVER_INSERT(covp, &m_cases[i], parameters);
///         }
///     }

#define VL_COVER_INSERT(covcontextp, countp, parameters) \
    do { \
        auto const ccontextp = covcontextp; \
        ccontextp->_inserti(countp); \
        ccontextp->_insertf(__FILE__, __LINE__); \
        ccontextp->_insertp(parameters); \
    } while (false)

inline void VL_COV_TOGGLE_CHG_ST_I(const int width, uint32_t* covp, const IData newData,
                                   const IData oldData) {
    const IData chgData = newData ^ oldData;
    for (int i = 0; i < width; ++i) {
        *(covp + 2 * i + ((newData >> i) & 1)) += (chgData >> i) & 1;
    }
}

inline void VL_COV_TOGGLE_CHG_ST_Q(const int width, uint32_t* covp, const QData newData,
                                   const QData oldData) {
    const QData chgData = newData ^ oldData;
    for (int i = 0; i < width; ++i) {
        *(covp + 2 * i + ((newData >> i) & 1)) += (chgData >> i) & 1;
    }
}

inline void VL_COV_TOGGLE_CHG_ST_W(const int width, uint32_t* covp, WDataInP newData,
                                   WDataInP oldData) {
    for (int i = 0; i < VL_WORDS_I(width); ++i) {
        const EData chgData = newData[i] ^ oldData[i];
        if (chgData) {
            for (int j = 0; j < std::min(VL_EDATASIZE, width - i * VL_EDATASIZE); ++j) {
                *(covp + (i * VL_EDATASIZE + j) * 2 + ((newData[i] >> j) & 1))
                    += (chgData >> j) & 1;
            }
        }
    }
}

inline void VL_COV_TOGGLE_CHG_MT_I(const int width, std::atomic<uint32_t>* covp,
                                   const IData newData, const IData oldData) VL_MT_SAFE {
    const IData chgData = newData ^ oldData;
    for (int i = 0; i < width; ++i) {
        if (VL_BITISSET_I(chgData, i)) {
            (covp + 2 * i + ((newData >> i) & 1))->fetch_add(1, std::memory_order_relaxed);
        }
    }
}

inline void VL_COV_TOGGLE_CHG_MT_Q(const int width, std::atomic<uint32_t>* covp,
                                   const QData newData, const QData oldData) VL_MT_SAFE {
    const QData chgData = newData ^ oldData;
    for (int i = 0; i < width; ++i) {
        if (VL_BITISSET_Q(chgData, i)) {
            (covp + 2 * i + ((newData >> i) & 1))->fetch_add(1, std::memory_order_relaxed);
        }
    }
}

inline void VL_COV_TOGGLE_CHG_MT_W(const int width, std::atomic<uint32_t>* covp, WDataInP newData,
                                   WDataInP oldData) VL_MT_SAFE {
    for (int i = 0; i < VL_WORDS_I(width); ++i) {
        const EData chgData = newData[i] ^ oldData[i];
        if (chgData) {
            for (int j = 0; j < std::min(VL_EDATASIZE, width - i * VL_EDATASIZE); ++j) {
                if (VL_BITISSET_E(chgData, j)) {
                    (covp + (i * VL_EDATASIZE + j) * 2 + ((newData[i] >> j) & 1))
                        ->fetch_add(1, std::memory_order_relaxed);
                }
            }
        }
    }
}

//=============================================================================
//  VerilatedCov
/// Per-VerilatedContext coverage data class.
/// All public methods in this class are thread safe.
///
/// This structure is accessed and constructed on first access via
/// VerilatedContext::coveragep()

class VerilatedCovContext VL_NOT_FINAL : public VerilatedVirtualBase {
    VL_UNCOPYABLE(VerilatedCovContext);

public:
    // METHODS
    /// Return default filename, may override with +verilator+coverage+file
    std::string defaultFilename() VL_MT_SAFE;
    /// Make all data per_instance, overriding point's per_instance
    void forcePerInstance(bool flag) VL_MT_SAFE;
    /// Write all coverage data to a file
    void write() VL_MT_SAFE { write(defaultFilename()); }
    void write(const std::string& filename) VL_MT_SAFE;
    /// Clear coverage points (and call delete on all items)
    void clear() VL_MT_SAFE;
    /// Clear items not matching the provided string
    void clearNonMatch(const char* matchp) VL_MT_SAFE;
    /// Zero coverage points
    void zero() VL_MT_SAFE;

    // METHODS - public but Internal use only

    // Insert a coverage item
    // We accept from 1-30 key/value pairs, all as strings.
    // Call _insert1, followed by _insert2 and _insert3
    // Do not call directly; use VL_COVER_INSERT or higher level macros instead
    // _insert1: Remember item pointer with count.  (Not const, as may add zeroing function)
    void _inserti(uint32_t* itemp) VL_MT_SAFE;
    void _inserti(uint64_t* itemp) VL_MT_SAFE;
    void _inserti(uint32_t* itemp, const void* weightObjectp,
                  VerilatedCovWeightFunc weightFuncp) VL_MT_SAFE;
    // _insert2: Set default filename and line number
    void _insertf(const char* filename, int lineno) VL_MT_SAFE;
    // _insert3: Set parameters
    void _insertp(const VerilatedCovParameter* parameters, size_t size);

    // Allows inserting via VL_COVER_INSERT with an initializer list or std::array, etc.
    template <typename T>
    auto _insertp(const T& source) {
        _insertp(std::data(source), source.size());
    }

protected:
    friend class VerilatedCovImp;
    // CONSTRUCTORS
    // Internal: Only made as part of VerilatedCovImp
    VerilatedCovContext() = default;
    ~VerilatedCovContext() override = default;

    // METHODS
    // Internal: access to implementation class
    VerilatedCovImp* impp() VL_MT_SAFE { return reinterpret_cast<VerilatedCovImp*>(this); }
};

// $coverage_control
inline int VL_COVERAGE_CONTROL(VerilatedCovContext* covp, int control, int coverageType,
                               int scope) VL_MT_SAFE {
    if (control == VL_SV_COV_RESET && coverageType == VL_SV_COV_ALL && scope == VL_SV_COV_HIER) {
        covp->zero();
        return VL_SV_COV_OK;
    }
    return VL_SV_COV_ERROR;
}

//=============================================================================
//  VerilatedCov
/// Coverage global class.
///
/// Global class that accesses via current thread's context's
/// VerilatedCovContext.  This class is provided only for
/// backward-compatibility, use VerilatedContext::coveragep() instead.

#ifndef VL_NO_LEGACY
class VerilatedCov final {
    VL_UNCOPYABLE(VerilatedCov);

public:
    // METHODS
    /// Return default filename for the current thread
    static std::string defaultFilename() VL_MT_SAFE { return threadCovp()->defaultFilename(); }
    /// Write all coverage data to a file for the current thread
    static void write() VL_MT_SAFE { write(defaultFilename()); }
    static void write(const std::string& filename) VL_MT_SAFE { threadCovp()->write(filename); }
    /// Clear coverage points (and call delete on all items) for the current thread
    static void clear() VL_MT_SAFE { threadCovp()->clear(); }
    /// Clear items not matching the provided string for the current thread
    static void clearNonMatch(const char* matchp) VL_MT_SAFE {
        threadCovp()->clearNonMatch(matchp);
    }
    /// Zero coverage points for the current thread
    static void zero() VL_MT_SAFE { threadCovp()->zero(); }

private:
    // Current thread's coverage structure
    static VerilatedCovContext* threadCovp() VL_MT_SAFE;
};
#endif  // VL_NO_LEGACY

#endif  // Guard
