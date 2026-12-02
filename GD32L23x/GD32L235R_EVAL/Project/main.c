/*!
    \file    main.c
    \brief   running led

    \version 2026-02-10, V2.6.0, demo for GD32L23x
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

#include "gd32l23x.h"
#include "gd32l235r_eval.h"
#include <stdio.h>
#include "tx_api.h"
#define INIT_THREAD_PRIORITY      1
#define LED_THREAD_PRIORITY       8
#define DEMO_STACK_SIZE       (512)
#define DEMO_BYTE_POOL_SIZE   (4096)



void led1_thread_entry(ULONG thread_input);
void led2_thread_entry(ULONG thread_input);
void init_thread_entry(ULONG thread_input);

/* Binary semaphore handle definition. */
TX_SEMAPHORE binary_semaphore;

TX_THREAD init_thread;
TX_THREAD led1_thread;
TX_THREAD led2_thread;
TX_BYTE_POOL    byte_pool_0;

/*!
    \brief      main function
    \param[in]  none
    \param[out] none
    \retval     none
*/
int main(void)
{
    /* init task */
    /* start scheduler */

    tx_kernel_enter();
}

void tx_application_define(void *first_unused_memory)
{
    CHAR *pointer = TX_NULL;

    /* Create a byte memory pool from which to allocate the thread stacks. */
    tx_byte_pool_create(&byte_pool_0, "byte pool 0", first_unused_memory, DEMO_BYTE_POOL_SIZE);

    /* Allocate the stack for init_thread. */
    tx_byte_allocate(&byte_pool_0, (VOID **)&pointer, DEMO_STACK_SIZE, TX_NO_WAIT);
    /* Create init thread. */
    tx_thread_create(&init_thread, "init thread", init_thread_entry, 0,
                     pointer, DEMO_STACK_SIZE,
                     INIT_THREAD_PRIORITY, INIT_THREAD_PRIORITY, TX_NO_TIME_SLICE, TX_AUTO_START);

    /* Allocate the stack for led1_thread. */
    tx_byte_allocate(&byte_pool_0, (VOID **)&pointer, DEMO_STACK_SIZE, TX_NO_WAIT);
    /* Create led1 thread. */
    tx_thread_create(&led1_thread, "led1 thread", led1_thread_entry, 0,
                     pointer, DEMO_STACK_SIZE,
                     LED_THREAD_PRIORITY, LED_THREAD_PRIORITY, TX_NO_TIME_SLICE, TX_AUTO_START);

    /* Allocate the stack for led2_thread. */
    tx_byte_allocate(&byte_pool_0, (VOID **)&pointer, DEMO_STACK_SIZE, TX_NO_WAIT);
    /* Create led2 thread. */
    tx_thread_create(&led2_thread, "led2 thread", led2_thread_entry, 0,
                     pointer, DEMO_STACK_SIZE,
                     LED_THREAD_PRIORITY, LED_THREAD_PRIORITY, TX_NO_TIME_SLICE, TX_AUTO_START);

    /* Create the semaphore used by led2_thread (key event). */
    tx_semaphore_create(&binary_semaphore, "binary_semaphore", 0);
}


/*!
    \brief      init task
    \param[in]  pvParameters not used
    \param[out] none
    \retval     none
*/
void init_thread_entry(ULONG thread_input)
{
    gd_eval_key_init(KEY_WAKEUP, KEY_MODE_EXTI);
    gd_eval_com_init(EVAL_COM);

    printf("System booted, init_thread_entry started.\r\n");

    gd_eval_led_init(LED1);
    gd_eval_led_on(LED1);
    gd_eval_led_init(LED2);
    gd_eval_led_off(LED2);
    /* create a binary semaphore. */
    
    /* start toggle LED task every 500ms */
    
    

    for( ;; ){
        tx_thread_suspend(tx_thread_identify());
    }
}

/*!
    \brief      LED1 task
    \param[in]  pvParameters not used
    \param[out] none
    \retval     none
*/
void led1_thread_entry(ULONG thread_input)
{
    uint32_t heartbeat = 0U;

    printf("led1_thread_entry started.\r\n");
    for( ;; ){
        /* toggle LED1 each 500ms */
        printf("led1_thread_entry heartbeat %lu\r\n", (unsigned long)heartbeat++);
        gd_eval_led_toggle(LED1);
        tx_thread_sleep(50);
    }
}

/*!
    \brief      LED2 task
    \param[in]  pvParameters not used
    \param[out] none
    \retval     none
*/
void led2_thread_entry(ULONG thread_input)
{
    UINT err = TX_NOT_AVAILABLE;
    printf("led2_thread_entry created, waiting for key event.\r\n");
    for( ;; ){
        if(binary_semaphore.tx_semaphore_id != 0U){
            err = tx_semaphore_get(&binary_semaphore, TX_WAIT_FOREVER);
            if(TX_SUCCESS == err){
                printf("The key of Wakeup is pressed.\r\n");
                gd_eval_led_toggle(LED2);
            }
        }
        else if(TX_SUCCESS != err){
            tx_thread_sleep(1);
        }
    }
}
