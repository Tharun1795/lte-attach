/**
 * @file    main.c
 * @brief   LTE Attach Call Flow Simulator - Entry Point
 * @details Educational tool demonstrating 4G LTE Initial Attach procedure
 *          with industry-standard code structure.
 *
 * SPECIFICATIONS COVERED:
 *   - 3GPP TS 24.301 : NAS protocol (EMM/ESM)
 *   - 3GPP TS 36.331 : RRC protocol
 *   - 3GPP TS 33.401 : EPS security (AKA, key derivation)
 *   - 3GPP TS 23.401 : EPS system architecture
 *   - 3GPP TS 29.274 : GTPv2-C (S11/S5 interfaces)
 *
 * BUILD:
 *   make clean && make
 *   ./lte_attach_sim
 *
 * AUTHOR: LTE Protocol Stack Simulator
 * DATE:   2026
 */

#include "lte_common.h"

/* External: attach flow orchestrator */
extern int lte_execute_attach_flow(void);

int main(int argc, char *argv[])
{
    int ret;

    (void)argc;
    (void)argv;

    /* Seed random number generator (for simulated crypto values) */
    srand((unsigned int)time(NULL));

    printf("\n");
    printf("  ╔═════════════════════════════════════════════════╗\n");
    printf("  ║   4G LTE ATTACH CALL FLOW SIMULATOR            ║\n");
    printf("  ║   Industry-style code structure demo            ║\n");
    printf("  ║   Specs: TS 24.301 / TS 36.331 / TS 33.401     ║\n");
    printf("  ╚═════════════════════════════════════════════════╝\n");
    printf("\n");

    /* Execute the complete attach flow */
    ret = lte_execute_attach_flow();

    if (ret == LTE_SUCCESS) {
        printf("\n\033[1;32m[RESULT] LTE Attach procedure completed successfully!\033[0m\n\n");
    } else {
        printf("\n\033[1;31m[RESULT] LTE Attach procedure FAILED (error=%d)\033[0m\n\n", ret);
    }

    return ret;
}
