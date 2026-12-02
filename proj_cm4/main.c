/******************************************************************************
* File Name:   main.c
*
* Description: This is the source code for CM4 in the MultiCore IPC Pipes
*              Application for ModusToolbox.
*
* Related Document: See README.md
*
*
*******************************************************************************
* Copyright 2026-YEAR Cypress Semiconductor $
*******************************************************************************/

#include "cy_pdl.h"
#include "cybsp.h"

/*******************************************************************************
* Macros
*******************************************************************************/
/* IPC channel number */
#define USED_IPC_CHANNEL        7

/* Notify interrupt number. This interrupt is handled by notified core (CM0+) */
#define IPC_NOTIFY_INT_NUMBER   7

/*******************************************************************************
* Function Name: main
********************************************************************************
* Summary:
* This is the main function for the CM4 core.
*
* Parameters:
*  none
*
* Return:
*  int
*
*******************************************************************************/
int main(void)
{
    uint32_t  u32Led= 0;
    cy_rslt_t result;

    /* Initialize the device and board peripherals */
    result = cybsp_init();
    if (result != CY_RSLT_SUCCESS)
    {
        CY_ASSERT(0);
    }

    /* Enable global interrupts */
    __enable_irq();

    /* At first force release the lock state. */
    (void)Cy_IPC_Drv_LockRelease(Cy_IPC_Drv_GetIpcBaseAddress(USED_IPC_CHANNEL), CY_IPC_NO_NOTIFICATION);

    /* Note: Wait until the CM0+ IPC server is started
     * After the CM0+ IPC server is started, the corresponding number of the INTR_MASK is set.
     * So in this case CM4 can recognize whether the server has started or not by the INTR_MASK status.
     */
    while (((1uL << (USED_IPC_CHANNEL)) !=
        Cy_IPC_Drv_ExtractAcquireMask(Cy_IPC_Drv_GetInterruptMask(Cy_IPC_Drv_GetIntrBaseAddr(USED_IPC_CHANNEL)))))
    {
    }

    for (;;)
    {
        /* Wait 0.5 [s] */
        Cy_SysLib_Delay(500);

        /* Send the message to the M0+ through IPC */
        Cy_IPC_Drv_SendMsgWord(Cy_IPC_Drv_GetIpcBaseAddress(USED_IPC_CHANNEL),(1u << IPC_NOTIFY_INT_NUMBER),u32Led);


        /* Wait until the CM0+ get the message and release the lock. */
        bool status = true;
        do
        {
            status = Cy_IPC_Drv_IsLockAcquired(Cy_IPC_Drv_GetIpcBaseAddress(USED_IPC_CHANNEL));
        } while(status);

        u32Led = (u32Led + 1u) % 2u;
    }
}

/* [] END OF FILE */
