/******************************************************************************
	STM32 XXX I2C
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: STM32-XXX
*******************************************************************************/
#include <stm32f411_i2c.h>
#include <stm32f411_nvic.h>

/*** Define and Macro ***/
#define START_TIME_OUT 1000

/*** I2C Procedure & Function Definition ***/
static inline void I2C_Enable_Event_Interrupt(I2C_TypeDef *I2Cx)
{
    /* Enable the event interrupt (SB, ADDR, TXE, RXNE, STOPF) */
    I2Cx->CR2 |= I2C_CR2_ITEVTEN;
}

static inline void I2C_Enable_Error_Interrupt(I2C_TypeDef *I2Cx)
{
    /* Enable error interrupts (BERR, ARLO, OVR) */
    I2Cx->CR2 |= I2C_CR2_ITERREN;
}
static inline uint8_t _wait_flag(volatile uint32_t *reg, uint32_t mask, volatile uint32_t timeout) {
    while(!(*reg & mask) && timeout--);
    return timeout > 0;
}

/*** I2C1 ***/
void I2C1_Clock( uint8_t state ) {
    if(state){
        SET_BIT(RCC->APB1ENR, RCC_APB1ENR_I2C1EN);
    } else {
        CLEAR_BIT(RCC->APB1ENR, RCC_APB1ENR_I2C1EN);
    }
}
void I2C1_EvNvic( uint8_t state ){
    if(state){
        exe()->write_bit_block(NVIC->ISER, 1, I2C1_EV_IRQn, 1);
        //NVIC_EnableIRQ(I2C1_EV_IRQn);  // Direct NVIC API for enabling interrupts
    } else {
        exe()->write_bit_block(NVIC->ICER, 1, I2C1_EV_IRQn, 0);
        //NVIC_DisableIRQ(I2C1_EV_IRQn);  // Direct NVIC API for disabling interrupts
    }
}
void I2C1_ErNvic( uint8_t state ) {
    if(state){
        exe()->write_bit_block(NVIC->ISER, 1, I2C1_ER_IRQn, 1);
    } else {
        exe()->write_bit_block(NVIC->ICER, 1, I2C1_ER_IRQn, 0);
    }
}
/*** I2C1 RUN ***/
void I2C1_Start(void) {
	volatile uint32_t time_out = 0;
	I2C1->CR1 |= I2C_CR1_START; // Generate start condition
	for ( time_out = START_TIME_OUT; !(I2C1->SR1 & I2C_SR1_SB) && time_out; time_out-- ); // Wait for start condition
}
void I2C1_Connect(uint16_t address, uint8_t rw) {
	uint8_t addr_byte = (uint8_t)((address << 1) | (rw & 0x01U));

	/* Write DR */
	exe()->write_block(&I2C1->DR, 8, 0, (uint32_t)addr_byte);

	while (!(I2C1->SR1 & I2C_SR1_ADDR)); // Wait for address sent
	(void)I2C1->SR2; // Clear ADDR flag
}
void I2C1_Master_Write(uint8_t data) {
	I2C1->DR = data; // Send data
	while (!(I2C1->SR1 & I2C_SR1_TXE)); // Wait for transmit data register empty
}
uint8_t I2C1_Master_Read(uint8_t ack_nack) {
	if (ack_nack) {
		I2C1->CR1 |= I2C_CR1_ACK; // Send ACK
	} else {
			I2C1->CR1 &= ~I2C_CR1_ACK; // Send NACK
	}
	while (!(I2C1->SR1 & I2C_SR1_RXNE)); // Wait for data received
	return I2C1->DR; // Return received data
}
void I2C1_Stop(void) {
	volatile uint32_t time_out = 0;
	I2C1->CR1 |= I2C_CR1_STOP; // Generate stop condition
	for ( time_out = 200; (I2C1->CR1 & I2C_CR1_STOP) && time_out; time_out-- ); // Wait for stop condition to be generated
}
uint8_t I2C1_Status(void) {
	return I2C1->SR1; // Return status register 1
}
/*** I2C2 ***/
void I2C2_Clock( uint8_t state ){
    if(state){
        SET_BIT(RCC->APB1ENR, RCC_APB1ENR_I2C2EN);
    } else {
        CLEAR_BIT(RCC->APB1ENR, RCC_APB1ENR_I2C2EN);
    }
}
void I2C2_EvNvic( uint8_t state ){
    if(state){
        exe()->write_bit_block(NVIC->ISER, 1, I2C2_EV_IRQn, 1);
    } else {
        exe()->write_bit_block(NVIC->ICER, 1, I2C2_EV_IRQn, 0);
    }
}
void I2C2_ErNvic( uint8_t state ){
    if(state){
        exe()->write_bit_block(NVIC->ISER, 1, I2C2_ER_IRQn, 1);
    } else {
        exe()->write_bit_block(NVIC->ICER, 1, I2C2_ER_IRQn, 0);
    }
}
/*** I2C2 RUN ***/
void I2C2_Start(void) {
	I2C2->CR1 |= I2C_CR1_START; // Generate start condition
	while (!(I2C2->SR1 & I2C_SR1_SB)); // Wait for start condition
}
void I2C2_Connect(uint16_t address, uint8_t rw) {
	uint8_t addr_byte = (uint8_t)((address << 1) | (rw & 0x01U));

	/* Write DR */
	exe()->write_block(&I2C2->DR, 8, 0, (uint32_t)addr_byte);

	while (!(I2C2->SR1 & I2C_SR1_ADDR)); // Wait for address sent
	(void)I2C2->SR2; // Clear ADDR flag
}
void I2C2_Master_Write(uint8_t data) {
	I2C2->DR = data; // Send data
	while (!(I2C2->SR1 & I2C_SR1_TXE)); // Wait for transmit data register empty
}
uint8_t I2C2_Master_Read(uint8_t ack_nack) {
	if (ack_nack) {
		I2C2->CR1 |= I2C_CR1_ACK; // Send ACK
		} else {
			I2C2->CR1 &= ~I2C_CR1_ACK; // Send NACK
	}
	while (!(I2C2->SR1 & I2C_SR1_RXNE)); // Wait for data received
	return I2C2->DR; // Return received data
}
void I2C2_Stop(void) {
	volatile uint32_t time_out = 0;
	I2C2->CR1 |= I2C_CR1_STOP; // Generate stop condition
	for ( time_out = 200; (I2C2->CR1 & I2C_CR1_STOP) && time_out; time_out-- ); // Wait for stop condition to be generated
}
uint8_t I2C2_Status(void) {
	return I2C2->SR1; // Return status register 1
}
/*** I2C3 ***/
void I2C3_Clock( uint8_t state ){
    if(state){
        SET_BIT(RCC->APB1ENR, RCC_APB1ENR_I2C3EN);
    } else {
        CLEAR_BIT(RCC->APB1ENR, RCC_APB1ENR_I2C3EN);
    }
}
void I2C3_EvNvic( uint8_t state ){
    if(state){
        exe()->write_bit_block(NVIC->ISER, 1, I2C3_EV_IRQn, 1);
    } else {
        exe()->write_bit_block(NVIC->ICER, 1, I2C3_EV_IRQn, 0);
    }
}
void I2C3_ErNvic( uint8_t state ){
    if(state){
        exe()->write_bit_block(NVIC->ISER, 1, I2C3_ER_IRQn, 1);
    } else {
        exe()->write_bit_block(NVIC->ICER, 1, I2C3_ER_IRQn, 0);
    }
}
/*** I2C3 RUN ***/
void I2C3_Start(void) {
	I2C3->CR1 |= I2C_CR1_START; // Generate start condition
	while (!(I2C3->SR1 & I2C_SR1_SB)); // Wait for start condition
}
void I2C3_Connect(uint16_t address, uint8_t rw) {
	uint8_t addr_byte = (uint8_t)((address << 1) | (rw & 0x01U));

	/* Write DR */
	exe()->write_block(&I2C3->DR, 8, 0, (uint32_t)addr_byte);

	while (!(I2C3->SR1 & I2C_SR1_ADDR)); // Wait for address sent
	(void)I2C3->SR2; // Clear ADDR flag
}
void I2C3_Master_Write(uint8_t data) {
	I2C3->DR = data; // Send data
	while (!(I2C3->SR1 & I2C_SR1_TXE)); // Wait for transmit data register empty
}
uint8_t I2C3_Master_Read(uint8_t ack_nack) {
	if (ack_nack) {
		I2C3->CR1 |= I2C_CR1_ACK; // Send ACK
		} else {
			I2C3->CR1 &= ~I2C_CR1_ACK; // Send NACK
	}
	while (!(I2C3->SR1 & I2C_SR1_RXNE)); // Wait for data received
	return I2C3->DR; // Return received data
}
void I2C3_Stop(void) {
	volatile uint32_t time_out = 0;
	I2C3->CR1 |= I2C_CR1_STOP; // Generate stop condition
	for ( time_out = 200; (I2C3->CR1 & I2C_CR1_STOP) && time_out; time_out-- ); // Wait for stop condition to be generated
}
uint8_t I2C3_Status(void) {
	return I2C3->SR1; // Return status register 1
}
/**************************************************************************************************/
/*** I2C1 INIC Handler ***/
static STM32FXXX_I2C1_Handler stm32fxxx_i2c1_setup = {
	.start = I2C1_Start,
	.connect = I2C1_Connect,
	.master_write = I2C1_Master_Write,
	.master_read = I2C1_Master_Read,
	.stop = I2C1_Stop,
	.status = I2C1_Status,
};

STM32FXXX_I2C1_Handler*  i2c1(void){ return (STM32FXXX_I2C1_Handler*) &stm32fxxx_i2c1_setup; }

/*** I2C2 INIC Handler ***/
static STM32FXXX_I2C2_Handler stm32fxxx_i2c2_setup = {
	.start = I2C2_Start,
	.connect = I2C2_Connect,
	.master_write = I2C2_Master_Write,
	.master_read = I2C2_Master_Read,
	.stop = I2C2_Stop,
	.status = I2C2_Status,
};

STM32FXXX_I2C2_Handler*  i2c2(void){ return (STM32FXXX_I2C2_Handler*) &stm32fxxx_i2c2_setup; }

/*** I2C3 INIC Handler ***/
static STM32FXXX_I2C3_Handler stm32fxxx_i2c3_setup = {
	.start = I2C3_Start,
	.connect = I2C3_Connect,
	.master_write = I2C3_Master_Write,
	.master_read = I2C3_Master_Read,
	.stop = I2C3_Stop,
	.status = I2C3_Status,
};

STM32FXXX_I2C3_Handler*  i2c3(void){ return (STM32FXXX_I2C3_Handler*) &stm32fxxx_i2c3_setup; }

/*** EOF ***/

