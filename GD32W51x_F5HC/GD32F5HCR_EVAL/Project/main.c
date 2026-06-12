/*!
    \file    main.c
    \brief   ThreadX demo for GD32W51x_F5HC
*/
#include "gd32w51x_f5hc.h"
#include "gd32f5hcr_eval.h"
#include "tx_api.h"
#include <stdio.h>

#define DEMO_STACK_SIZE     512
#define DEMO_BYTE_POOL_SIZE 8192

TX_THREAD    led1_thread;
TX_THREAD    led2_thread;
TX_SEMAPHORE semaphore_0;
TX_BYTE_POOL byte_pool_0;

void led1_thread_entry(ULONG thread_input);
void led2_thread_entry(ULONG thread_input);

int main(void)
{
    nvic_priority_group_set(NVIC_PRIGROUP_PRE4_SUB0);
    tx_kernel_enter();
}

void tx_application_define(void *first_unused_memory)
{
    CHAR *pointer = TX_NULL;

    gd_eval_key_init(KEY_TAMPER_WAKEUP, KEY_MODE_EXTI);
    gd_eval_com_init(EVAL_COM0);
    printf("System booted, ThreadX started.\r\n");

    gd_eval_led_init(LED1);
    gd_eval_led_on(LED1);
    gd_eval_led_init(LED2);
    gd_eval_led_off(LED2);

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

void led1_thread_entry(ULONG thread_input)
{
    ULONG heartbeat = 0U;
    (void)thread_input;
    printf("led1_thread started.\r\n");
    while(1) {
        /* toggle LED1 each 500ms (50 ticks * 10ms) */
        printf("led1_thread heartbeat %lu\r\n", (unsigned long)heartbeat++);
        gd_eval_led_toggle(LED1);
        tx_thread_sleep(50);
    }
}

void led2_thread_entry(ULONG thread_input)
{
    UINT status;
    (void)thread_input;
    printf("led2_thread started, waiting for key event.\r\n");
    while(1) {
        status = tx_semaphore_get(&semaphore_0, TX_WAIT_FOREVER);
        if(TX_SUCCESS == status) {
            printf("The key of Wakeup is pressed.\r\n");
            gd_eval_led_toggle(LED2);
        }
        tx_thread_sleep(2);
    }
}
