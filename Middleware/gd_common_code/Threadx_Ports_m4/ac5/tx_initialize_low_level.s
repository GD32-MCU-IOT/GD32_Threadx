;/**************************************************************************/
;/*                                                                        */
;/*       Copyright (c) 2024 Microsoft Corporation.        */
;/*                                                                        */
;/**************************************************************************/
;
;   Adapted for GD32F4xx (Cortex-M4 / AC5) from:
;   Middleware/Third_Party/threadx-6.5.0.202601_rel/ports/cortex_m4/ac5/example_build/tx_initialize_low_level.s
;
;   Changes vs original example_build:
;   1. Added TX_INCLUDE_USER_DEFINE_FILE / tx_user.h include block.
;   2. SYSTEM_CLOCK driven by TX_SYSTEM_CLOCK (defined in tx_user.h).
;   3. Removed standalone STACK/HEAP AREAs – GD32 startup already defines them.
;   4. Removed AREA RESET / __tx_vectors – GD32 startup
;      owns the vector table as "__Vectors".
;   5. Removed Reset_Handler and __user_initial_stackheap – startup handles them.
;   6. IMPORT |Image$$ZI$$Limit| → IMPORT |Image$$RW_IRAM1$$ZI$$Limit|
;      (GD32 Keil default scatter uses RW_IRAM1, not the generic ZI region).
;   7. __tx_vectors references replaced by __Vectors.
;   8. Added SysTick_Handler as co-label of __tx_SysTickHandler so that GD32
;      startup's "DCD SysTick_Handler" vector entry is overridden (non-weak).

#ifdef TX_INCLUDE_USER_DEFINE_FILE
#include "tx_user.h"
#endif

    IMPORT  _tx_thread_system_stack_ptr
    IMPORT  _tx_initialize_unused_memory
    IMPORT  _tx_timer_interrupt
    IMPORT  __Vectors
    IMPORT  |Image$$RW_IRAM1$$ZI$$Limit|

#ifdef TX_SYSTEM_CLOCK
SYSTEM_CLOCK        EQU     TX_SYSTEM_CLOCK
#else
#error "TX_SYSTEM_CLOCK is not defined. Please define it in tx_user.h."
#endif
SYSTICK_CYCLES      EQU     ((SYSTEM_CLOCK / 100) -1)

    AREA ||.text||, CODE, READONLY
    PRESERVE8

;/**************************************************************************/
;/*                                                                        */
;/*  FUNCTION                                               RELEASE        */
;/*                                                                        */
;/*    _tx_initialize_low_level                          Cortex-M4/AC5     */
;/*                                                           6.1          */
;/*  AUTHOR                                                                */
;/*                                                                        */
;/*    William E. Lamie, Microsoft Corporation.                            */
;/*                                                                        */
;/*  DESCRIPTION                                                           */
;/*                                                                        */
;/*    This function is responsible for any low-level processor            */
;/*    initialization, including setting up interrupt vectors, setting     */
;/*    up a periodic timer interrupt source, saving the system stack       */
;/*    pointer for use in ISR processing later, and finding the first      */
;/*    available RAM memory address for tx_application_define.             */
;/*                                                                        */
;/**************************************************************************/
;VOID   _tx_initialize_low_level(VOID)
;{
    EXPORT  _tx_initialize_low_level
_tx_initialize_low_level
;
;    /* Disable interrupts during ThreadX initialization.  */
;
    CPSID   i
;
;    /* Set base of available memory to end of non-initialised RAM area.  */
;
    LDR     r0, =_tx_initialize_unused_memory       ; Build address of unused memory pointer
    LDR     r1, =|Image$$RW_IRAM1$$ZI$$Limit|       ; First free address (GD32 scatter RW_IRAM1)
    ADD     r1, r1, #4                              ;
    STR     r1, [r0]                                ; Setup first unused memory pointer
;
;    /* Setup Vector Table Offset Register.  */
;
    MOV     r0, #0xE000E000                         ; Build address of NVIC registers
    LDR     r1, =__Vectors                          ; Pickup address of GD32 vector table
    STR     r1, [r0, #0xD08]                        ; Set vector table address
;
;    /* Set system stack pointer from vector value.  */
;
    LDR     r0, =_tx_thread_system_stack_ptr        ; Build address of system stack pointer
    LDR     r1, =__Vectors                          ; Pickup address of vector table
    LDR     r1, [r1]                                ; Pickup reset stack pointer
    STR     r1, [r0]                                ; Save system stack pointer
;
;    /* Configure SysTick.  */
;
    MOV     r0, #0xE000E000                         ; Build address of NVIC registers
    LDR     r1, =SYSTICK_CYCLES
    STR     r1, [r0, #0x14]                         ; Setup SysTick Reload Value
    MOV     r1, #0x7                                ; Build SysTick Control Enable Value
    STR     r1, [r0, #0x10]                         ; Setup SysTick Control
;
;    /* Configure handler priorities.  */
;
    LDR     r1, =0x00000000                         ; Rsrv, UsgF, BusF, MemM
    STR     r1, [r0, #0xD18]                        ; Setup System Handlers 4-7 Priority Registers

    LDR     r1, =0xFF000000                         ; SVCl, Rsrv, Rsrv, Rsrv
    STR     r1, [r0, #0xD1C]                        ; Setup System Handlers 8-11 Priority Registers
                                                    ; Note: SVC must be lowest priority, which is 0xFF

    LDR     r1, =0x40FF0000                         ; SysT, PnSV, Rsrv, DbgM
    STR     r1, [r0, #0xD20]                        ; Setup System Handlers 12-15 Priority Registers
                                                    ; Note: PnSV must be lowest priority, which is 0xFF
;
;    /* Return to caller.  */
;
    BX      lr
;}


;/* Define shells for each of the unused vectors.  */
;
    EXPORT  __tx_BadHandler
__tx_BadHandler
    B       __tx_BadHandler

    EXPORT  __tx_SVCallHandler
__tx_SVCallHandler
    B       __tx_SVCallHandler

    EXPORT  __tx_IntHandler
__tx_IntHandler
; VOID InterruptHandler (VOID)
; {
    PUSH    {r0, lr}

;    /* Do interrupt handler work here */
;    /* .... */

    POP     {r0, lr}
    BX      LR
; }

;/* SysTick: export both __tx_SysTickHandler and SysTick_Handler so that     */
;/* GD32 startup's "DCD SysTick_Handler" vector entry is properly overridden.*/
    EXPORT  __tx_SysTickHandler
    EXPORT  SysTick_Handler
__tx_SysTickHandler
SysTick_Handler
; VOID TimerInterruptHandler (VOID)
; {
;
    PUSH    {r0, lr}
    BL      _tx_timer_interrupt
    POP     {r0, lr}
    BX      LR
; }

    EXPORT  __tx_NMIHandler
__tx_NMIHandler
    B       __tx_NMIHandler

    EXPORT  __tx_DBGHandler
__tx_DBGHandler
    B       __tx_DBGHandler

    ALIGN
    LTORG
    END
