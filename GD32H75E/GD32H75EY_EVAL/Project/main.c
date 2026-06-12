/*!
    \file    main.c
    \brief   running led

    \version 2026-02-26, V1.1.0, demo for GD32H75E
*/

/*
    Copyright (c) 2026, GigaDevice Semiconductor Inc.

    Redistribution and use in source and binary forms, with or without modification,
are permitted provided that the following conditions are met:

    1. Redistributions of source code must retain the above copyright notice, this
       list of conditions and the following disclaimer.
    2. Redistributions in binary form must reproduce the above copyright notice,
       this list of conditions and the following disclaimer in the documentation
       and/or other materials provided with the distribution.
    3. Neither the name of the copyright holder nor the names of its contributors
       may be used to endorse or promote products derived from this software without
       specific prior written permission.

    THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED.
IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT,
INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT
NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY
OF SUCH DAMAGE.
*/

#include "gd32h75e.h"
#include "gd32h75ey_eval.h"
#include "tx_api.h"
#include <stdio.h>

#define DEMO_STACK_SIZE       (512)
#define DEMO_BYTE_POOL_SIZE   (4096)

void led1_thread_entry(ULONG thread_input);
void led2_thread_entry(ULONG thread_input);

void cache_enable(void);
void mpu_config(void);

TX_THREAD       led1_thread;
TX_THREAD       led2_thread;
TX_SEMAPHORE    semaphore_0;
TX_BYTE_POOL    byte_pool_0;

/*!
    \brief      main function
    \param[in]  none
    \param[out] none
    \retval     none
*/
int main(void)
{
    /* enable the CPU cache */
    cache_enable();
    mpu_config();
    /* configure 4 bits pre-emption priority */
    nvic_priority_group_set(NVIC_PRIGROUP_PRE4_SUB0);

    /* Enter the ThreadX kernel. */
    tx_kernel_enter();
}

/*!
    \brief      Define what the initial system looks like.
    \param[in]  first_unused_memory
    \param[out] none
    \retval     none
*/
void tx_application_define(void *first_unused_memory)
{
    CHAR *pointer = TX_NULL;

    gd_eval_key_init(KEY_WAKEUP, KEY_MODE_EXTI);
    gd_eval_com_init(EVAL_COM);
    printf("System booted, ThreadX started.\r\n");

    gd_eval_led_init(LED3);
    gd_eval_led_on(LED3);
    gd_eval_led_init(LED4);
    gd_eval_led_off(LED4);

    /* Create a byte memory pool from which to allocate the thread stacks. */
    tx_byte_pool_create(&byte_pool_0, "byte pool 0", first_unused_memory, DEMO_BYTE_POOL_SIZE);

    /* Allocate the stack for led1_thread. */
    tx_byte_allocate(&byte_pool_0, (VOID **)&pointer, DEMO_STACK_SIZE, TX_NO_WAIT);
    /* Create led1 thread. */
    tx_thread_create(&led1_thread, "led1 thread", led1_thread_entry, 0,
                     pointer, DEMO_STACK_SIZE, 1, 1, TX_NO_TIME_SLICE, TX_AUTO_START);

    /* Allocate the stack for led2_thread. */
    tx_byte_allocate(&byte_pool_0, (VOID **)&pointer, DEMO_STACK_SIZE, TX_NO_WAIT);
    /* Create led2 thread. */
    tx_thread_create(&led2_thread, "led2 thread", led2_thread_entry, 0,
                     pointer, DEMO_STACK_SIZE, 8, 8, TX_NO_TIME_SLICE, TX_AUTO_START);

    /* Create the semaphore used by led2_thread (key event). */
    tx_semaphore_create(&semaphore_0, "semaphore 0", 0);
}

/*!
    \brief      LED1 task
    \param[in]  thread_input not used
    \param[out] none
    \retval     none
*/
void led1_thread_entry(ULONG thread_input)
{
    ULONG heartbeat = 0U;
    (void)thread_input;

    printf("led1_thread started.\r\n");

    while(1) {
        /* toggle LED3 each 500ms (50 ticks * 10ms) */
        printf("led1_thread heartbeat %lu\r\n", heartbeat++);
        gd_eval_led_toggle(LED3);
        tx_thread_sleep(50);
    }
}

/*!
    \brief      LED2 task: waits for WAKEUP key semaphore then toggles LED4
    \param[in]  thread_input not used
    \param[out] none
    \retval     none
*/
void led2_thread_entry(ULONG thread_input)
{
    UINT status;
    (void)thread_input;

    printf("led2_thread started, waiting for key event.\r\n");

    while(1) {
        status = tx_semaphore_get(&semaphore_0, TX_WAIT_FOREVER);
        if(TX_SUCCESS == status) {
            printf("The key of Wakeup is pressed.\r\n");
            gd_eval_led_toggle(LED4);
        }
        tx_thread_sleep(2);
    }
}

/*!
    \brief      enable the CPU cache
    \param[in]  none
    \param[out] none
    \retval     none
*/
void cache_enable(void)
{
    /* enable i-cache */
    SCB_EnableICache();
    /* enable d-cache */
    SCB_EnableDCache();
}

/*!
    \brief      configure the MPU attributes
    \param[in]  none
    \param[out] none
    \retval     none
*/
void mpu_config(void)
{
    mpu_region_init_struct mpu_init_struct;
    mpu_region_struct_para_init(&mpu_init_struct);

    /* disable the MPU */
    ARM_MPU_Disable();
    ARM_MPU_SetRegion(0, 0);

    /* configure the MPU attributes for the entire 4GB area, Reserved, no access */
    /* This configuration is highly recommended to prevent Speculative Prefetching of external memory,
       which may cause CPU read locks and even system errors */
    mpu_init_struct.region_base_address  = 0x0;
    mpu_init_struct.region_size          = MPU_REGION_SIZE_4GB;
    mpu_init_struct.access_permission    = MPU_AP_NO_ACCESS;
    mpu_init_struct.access_bufferable    = MPU_ACCESS_NON_BUFFERABLE;
    mpu_init_struct.access_cacheable     = MPU_ACCESS_NON_CACHEABLE;
    mpu_init_struct.access_shareable     = MPU_ACCESS_SHAREABLE;
    mpu_init_struct.region_number        = MPU_REGION_NUMBER0;
    mpu_init_struct.subregion_disable    = 0x87;
    mpu_init_struct.instruction_exec     = MPU_INSTRUCTION_EXEC_NOT_PERMIT;
    mpu_init_struct.tex_type             = MPU_TEX_TYPE0;
    mpu_region_config(&mpu_init_struct);
    mpu_region_enable();

    /* enable the MPU */
    ARM_MPU_Enable(MPU_MODE_PRIV_DEFAULT);
}
