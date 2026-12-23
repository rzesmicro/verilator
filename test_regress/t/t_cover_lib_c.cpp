// -*- mode: C++; c-file-style: "cc-mode" -*-
//*************************************************************************
//
// This program is free software; you can redistribute it and/or modify it
// under the terms of either the GNU Lesser General Public License Version 3
// or the Perl Artistic License Version 2.0.
// SPDX-FileCopyrightText: 2009-2017 Wilson Snyder
// SPDX-License-Identifier: LGPL-3.0-only OR Artistic-2.0
//
//*************************************************************************

#include "verilated_cov.h"

#include "svdpi.h"

#include <cstdio>
#include <cstring>
#include <iostream>

// These require the above. Comment prevents clang-format moving them
#include "TestCheck.h"

#include VM_PREFIX_INCLUDE

//======================================================================

double sc_time_stamp() { return 0; }

int errors = 0;

//======================================================================

const char* name() { return "main"; }

void hier_insert(VerilatedCovContext* covContextp, uint64_t* countp,
                 std::initializer_list<VerilatedCovParameter> parameters) {
    // This needs to be a function at one line number so all of the
    // line numbers for coverage are constant, otherwise instances won't combine.
    VL_COVER_INSERT(covContextp, countp, parameters);
}

int main() {
    uint32_t covers[1];
    uint64_t coverw[6];
    VerilatedCovContext* covContextp = Verilated::defaultContextp()->coveragep();

    std::initializer_list<VerilatedCovParameter> kept_one{{"hier", name()},
                                                          {"comment", "kept_one"}};
    std::initializer_list<VerilatedCovParameter> kept_two{{"hier", name()},
                                                          {"comment", "kept_two"}};
    std::initializer_list<VerilatedCovParameter> lost_three{{"hier", name()},
                                                            {"comment", "lost_three"}};

    VL_COVER_INSERT(covContextp, &covers[0], kept_one);
    VL_COVER_INSERT(covContextp, &coverw[0], kept_two);
    VL_COVER_INSERT(covContextp, &coverw[1], lost_three);

    std::initializer_list<VerilatedCovParameter> p1{
        {"hier", name()}, {"hier", "top.a0.pi"}, {"per_instance", "0"}};
    std::initializer_list<VerilatedCovParameter> p2{
        {"hier", name()}, {"hier", "top.a1.pi"}, {"per_instance", "0"}};
    std::initializer_list<VerilatedCovParameter> p3{
        {"hier", name()}, {"hier", "top.a0.npi"}, {"per_instance", "1"}};
    std::initializer_list<VerilatedCovParameter> p4{
        {"hier", name()}, {"hier", "top.a1.npi"}, {"per_instance", "1"}};

    hier_insert(covContextp, &coverw[2], p1);
    hier_insert(covContextp, &coverw[3], p2);
    hier_insert(covContextp, &coverw[4], p3);
    hier_insert(covContextp, &coverw[5], p4);

    covers[0] = 100;
    coverw[0] = 210;
    coverw[1] = 220;

    coverw[2] = 200;
    coverw[3] = 300;
    coverw[4] = 200;
    coverw[5] = 300;

#ifdef T_COVER_LIB
    TEST_CHECK_EQ(covContextp->defaultFilename(), "coverage.dat");
    covContextp->write(VL_STRINGIFY(TEST_OBJ_DIR) "/coverage1.dat");
    covContextp->forcePerInstance(true);
    covContextp->write(VL_STRINGIFY(TEST_OBJ_DIR) "/coverage1_per_instance.dat");
    covContextp->forcePerInstance(false);
    covContextp->clearNonMatch("kept_");
    covContextp->write(VL_STRINGIFY(TEST_OBJ_DIR) "/coverage2.dat");
    covContextp->zero();
    covContextp->write(VL_STRINGIFY(TEST_OBJ_DIR) "/coverage3.dat");
    covContextp->clear();
    Verilated::defaultContextp()->coverageFilename(VL_STRINGIFY(TEST_OBJ_DIR) "/coverage4.dat");
    TEST_CHECK_EQ(covContextp->defaultFilename(), VL_STRINGIFY(TEST_OBJ_DIR) "/coverage4.dat");
    covContextp->write();  // Uses defaultFilename()
#elif defined(T_COVER_LIB_LEGACY)
    TEST_CHECK_EQ(VerilatedCov::defaultFilename(), "coverage.dat");
    VerilatedCov::write(VL_STRINGIFY(TEST_OBJ_DIR) "/coverage1.dat");
    VerilatedCov::clearNonMatch("kept_");
    VerilatedCov::write(VL_STRINGIFY(TEST_OBJ_DIR) "/coverage2.dat");
    VerilatedCov::zero();
    VerilatedCov::write(VL_STRINGIFY(TEST_OBJ_DIR) "/coverage3.dat");
    VerilatedCov::clear();
    Verilated::defaultContextp()->coverageFilename(VL_STRINGIFY(TEST_OBJ_DIR) "/coverage4.dat");
    TEST_CHECK_EQ(VerilatedCov::defaultFilename(), VL_STRINGIFY(TEST_OBJ_DIR) "/coverage4.dat");
    VerilatedCov::write();  // Uses defaultFilename()
#else
#error
#endif

    printf("*-* All Finished *-*\n");
    return (errors ? 10 : 0);
}
