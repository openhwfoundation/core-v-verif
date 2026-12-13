// Copyright 2026 OpenHW Group
//
// Licensed under the Solderpad Hardware Licence, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//     https://solderpad.org
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.
//
// SPDX-License-Identifier: Apache-2.0 WITH SHL-2.0
//
// Description: Directed test for cv.elw as the final instruction of a
//              PULP hardware loop (GitHub issue cv32e40p#1089).

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#define ERR_CODE_TEST_1 1
#define ERR_CODE_TEST_2 2

static volatile uint32_t elw_event_word = 0xCAFEBABE;

// Execute a 3-instruction hardware loop with N iterations where cv.elw is
// the final instruction:
//   cv.setupi 0, N, 16   (lpstart = PC + 4, lpend = PC + 16)
//   addi      t0, t0, 1  (PC + 4)
//   addi      t0, t0, 1  (PC + 8)
//   cv.elw    a1, 0(a0)  (PC + 12 = lpend - 4, final instruction)
static uint32_t run_hwlp_elw_n1(volatile uint32_t *addr, uint32_t *elw_out) {
  register volatile uint32_t *a0 asm("a0") = addr;
  register uint32_t a1 asm("a1") = 0;
  register uint32_t t0 asm("t0") = 0;

  asm volatile(
      ".option push
	"
      ".option norvc
	"
      ".align 4
	"
      ".word 0x0012467b
	"  // cv.setupi 0, 1, 16
      "addi t0, t0, 1
	"
      "addi t0, t0, 1
	"
      ".word 0x0005358b
	"  // cv.elw a1, 0(a0)
      ".option pop
	"
      : "+r"(t0), "=r"(a1)
      : "r"(a0)
      : "memory");

  *elw_out = a1;
  return t0;
}

static uint32_t run_hwlp_elw_n4(volatile uint32_t *addr, uint32_t *elw_out) {
  register volatile uint32_t *a0 asm("a0") = addr;
  register uint32_t a1 asm("a1") = 0;
  register uint32_t t0 asm("t0") = 0;

  asm volatile(
      ".option push
	"
      ".option norvc
	"
      ".align 4
	"
      ".word 0x0042467b
	"  // cv.setupi 0, 4, 16
      "addi t0, t0, 1
	"
      "addi t0, t0, 1
	"
      ".word 0x0005358b
	"  // cv.elw a1, 0(a0)
      ".option pop
	"
      : "+r"(t0), "=r"(a1)
      : "r"(a0)
      : "memory");

  *elw_out = a1;
  return t0;
}

int main(int argc, char *argv[]) {
#if !defined(PULP) || !defined(CLUSTER)
  printf("SKIP: pulp_hardware_loop_elw_test requires PULP and CLUSTER.\n");
  return EXIT_SUCCESS;
#else
  uint32_t elw_val = 0;
  uint32_t count = 0;

  // Test 1: Single-iteration hardware loop ending with cv.elw (N = 1)
  count = run_hwlp_elw_n1(&elw_event_word, &elw_val);
  if (count != 2 || elw_val != 0xCAFEBABE) {
    printf("FAIL Test 1 (N=1): count=%lu (expected 2), elw_val=0x%08lx\n",
           (unsigned long)count, (unsigned long)elw_val);
    return ERR_CODE_TEST_1;
  }

  // Test 2: Multi-iteration hardware loop ending with cv.elw (N = 4)
  elw_val = 0;
  count = run_hwlp_elw_n4(&elw_event_word, &elw_val);
  if (count != 8 || elw_val != 0xCAFEBABE) {
    printf("FAIL Test 2 (N=4): count=%lu (expected 8), elw_val=0x%08lx\n",
           (unsigned long)count, (unsigned long)elw_val);
    return ERR_CODE_TEST_2;
  }

  printf("PASS: pulp_hardware_loop_elw_test completed cleanly.\n");
  return EXIT_SUCCESS;
#endif
}
