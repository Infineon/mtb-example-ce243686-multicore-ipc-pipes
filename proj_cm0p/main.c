/******************************************************************************
* File Name:   main.c
*
* Description: This is the source code for CM0+ in the MultiCore IPC Pipes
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
/* Flag Control */
#define HIGH            (1)
#define LOW             (0)

/* IPC channel number */
#define USED_IPC_CHANNEL        7

/* Release interrupt number. This interrupt is handled by notifier core (CM4) */
#define IPC_RELEASE_INT_NUMBER  6

/* Notify interrupt number. This interrupt is handled by notified core (CM0+) */
#define IPC_NOTIFY_INT_NUMBER   7

/*******************************************************************************
* Function Prototypes
********************************************************************************/
void IpcNotifyInt_ISR(void);

/*******************************************************************************
* Global Variables
********************************************************************************/
static cy_stc_sysint_t stcSysIntIpcNotifyInt =
{
    /* TVIIBE CM0+ takes the CPU interrupt (NVIC mux) line in intrSrc and the
     * system interrupt source in cm0pSrc. NvicMux0/1 are reserved by the SROM
     * system call infrastructure.
     */
    .intrSrc = NvicMux3_IRQn,
    .cm0pSrc = (cy_en_intr_t)(cpuss_interrupts_ipc_0_IRQn + USED_IPC_CHANNEL),
    .intrPriority = 2UL
};


/*******************************************************************************
* Function Name: main
********************************************************************************
* Summary:
* This is the main function for the CM0 core.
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
    cy_rslt_t result;

    /* Initialize the device and board peripherals */
    result = cybsp_init();
    if (result != CY_RSLT_SUCCESS)
    {
        CY_ASSERT(0);
    }

    /* enable interrupts */
    __enable_irq();

    /* Enable CM4. CY_CORTEX_M4_APPL_ADDR is calculated in linker script, check it in case of problems. */
    Cy_SysEnableCM4(CY_CORTEX_M4_APPL_ADDR);

    /* Setup IPC interrupt line */
    Cy_SysInt_Init(&stcSysIntIpcNotifyInt,IpcNotifyInt_ISR);
    
    /* Enable the interrupt */
    NVIC_EnableIRQ((IRQn_Type) NvicMux3_IRQn);

    /* Don't set the release interrupt. If user needs to use the release interrupt on the client side
     * user must set it after CM0+ server works.
     */
    Cy_IPC_Drv_SetInterruptMask(Cy_IPC_Drv_GetIntrBaseAddr(IPC_NOTIFY_INT_NUMBER),CY_IPC_NO_NOTIFICATION,(1uL << USED_IPC_CHANNEL));

    /* Initialize LEDs GPIO */
    Cy_GPIO_Pin_Init(CYBSP_USER_LED1_PORT, CYBSP_USER_LED1_PIN, &CYBSP_USER_LED1_config );

    for(;;)
    {
    }
}

/*******************************************************************************
* Function Name: IpcNotifyInt_ISR
********************************************************************************
* Summary:
*  IPC interrupt handler .
*
* Parameters:
*  None
*
* Return:
*  None
*******************************************************************************/
void IpcNotifyInt_ISR(void)
{
    uint32_t u32Led = 0;
    /* Get all the enabled pending interrupts */
    uint32_t intr = Cy_IPC_Drv_GetInterruptStatusMasked(Cy_IPC_Drv_GetIntrBaseAddr(IPC_NOTIFY_INT_NUMBER));
    uint32_t interruptMasked = Cy_IPC_Drv_ExtractAcquireMask(intr);

    /* Check if the interrupt is caused by the notifier channel */
    if (interruptMasked == (1uL << USED_IPC_CHANNEL))
    {
        /* Clear the interrupt */
        Cy_IPC_Drv_ClearInterrupt(Cy_IPC_Drv_GetIntrBaseAddr(IPC_NOTIFY_INT_NUMBER),CY_IPC_NO_NOTIFICATION,interruptMasked);

        if(CY_IPC_DRV_SUCCESS == Cy_IPC_Drv_ReadMsgWord(Cy_IPC_Drv_GetIpcBaseAddress(USED_IPC_CHANNEL), &u32Led))
        {
            switch(u32Led)
            {
                case 0:
                    /* cyhal_gpio_write(CYBSP_USER_LED, CYBSP_LED_STATE_ON);*/   /* Led 1 On */
                    Cy_GPIO_Write(CYBSP_USER_LED1_PORT, CYBSP_USER_LED1_PIN, HIGH);   /* Led 1 On */
                    break;
                case 1:
                    /* cyhal_gpio_write(CYBSP_USER_LED, CYBSP_LED_STATE_OFF);*/  /* Led 1 Off */
                    Cy_GPIO_Write(CYBSP_USER_LED1_PORT, CYBSP_USER_LED1_PIN, LOW);  /* Led 1 Off */
                    break;
                default:
                    break;
            }
        }
        /* Finally release the lock */
        Cy_IPC_Drv_ReleaseNotify(Cy_IPC_Drv_GetIpcBaseAddress(USED_IPC_CHANNEL), (1u << IPC_RELEASE_INT_NUMBER));
    }
}

/* [] END OF FILE */
