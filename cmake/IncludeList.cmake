set(INCLUDE_LIST ${INCLUDE_LIST}
        ${ARM_DIR}/arm-none-eabi/include
        ${PROJECT_PATH}/STM32-base/startup
        ${PROJECT_PATH}/STM32-base-STM32Cube/CMSIS/ARM/inc
        ${PROJECT_PATH}/STM32-base-STM32Cube/CMSIS/${SERIES_FOLDER}/inc
        ${PROJECT_PATH}/include
        ${PROJECT_PATH}/AppSm
        ${PROJECT_PATH}/drivers
        ${PROJECT_PATH}/drivers/Adc
        ${PROJECT_PATH}/drivers/Gpio
        ${PROJECT_PATH}/drivers/Lcd1602
        ${PROJECT_PATH}/drivers/Nvic
        ${PROJECT_PATH}/drivers/Pwm
        ${PROJECT_PATH}/drivers/Rcc
        ${PROJECT_PATH}/drivers/Timer
)

if (USE_HAL)
    set(INCLUDE_LIST ${INCLUDE_LIST} ${PROJECT_PATH}/STM32-base-STM32Cube/HAL/${SERIES_FOLDER}/inc)
endif ()
