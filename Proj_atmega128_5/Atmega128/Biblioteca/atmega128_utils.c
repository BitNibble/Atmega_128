/********************************************************************
	ATMEGA 128 UTILS
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega 128
Update:	  22122026
********************************************************************/
#include "atmega128.h"
#include <stdarg.h>

/*****************************/
/****       MACROS        ****/
/*****************************/
#define FTDELAY_SIZE 256
static unsigned int ft_Delay_Lock[FTDELAY_SIZE] = {0};
static unsigned int ftCounter[FTDELAY_SIZE] = {0};

/*** Local ***/
uint8_t _get_pos(uint8_t size_block, uint8_t block_n);
uint8_t _var_mask(uint8_t var, uint8_t Msk);
uint8_t _var_imask(uint8_t var, uint8_t Msk);
uint8_t _size_to_block(uint8_t size_block);
uint8_t _block_to_size(uint8_t block);
uint8_t _get_mask(uint8_t size_block, uint8_t Pos);
uint8_t _mask_pos(uint8_t Msk);
uint8_t _mask_data(uint8_t Msk, uint8_t data);

/*******************************************************************/
/***************** Procedure and Function definition ***************/
/*******************************************************************/
uint16_t readHLbyte(U_dbyte reg){
	return (reg.par.h.var << 8) | reg.par.l.var;
}
uint16_t readLHbyte(U_dbyte reg){
	return (reg.par.l.var << 8) | reg.par.h.var;
}
U_dbyte writeHLbyte(uint16_t val){
	U_dbyte reg; reg.par.h.var = (val >> 8) & 0xFF; reg.par.l.var = val & 0xFF; return reg;
}
U_dbyte writeLHbyte(uint16_t val){
	U_dbyte reg; reg.par.l.var = (val >> 8) & 0xFF; reg.par.h.var = val & 0xFF; return reg;
}
uint16_t swapbyte(uint16_t num){uint16_t tp; tp = (num << 8); return (num >> 8) | tp;}


/*******************************************************************/
/***************** Procedure and Function definition ***************/
/*******************************************************************/
uint16_t BAUDRATEnormal(uint32_t BAUD){uint32_t baudrate = F_CPU/16; baudrate /= BAUD; baudrate -= 1; return (uint16_t) baudrate;}
uint16_t BAUDRATEdouble(uint32_t BAUD){uint32_t baudrate = F_CPU/8; baudrate /= BAUD; baudrate -= 1; return (uint16_t) baudrate;}
uint16_t BAUDRATEsynchronous(uint32_t BAUD){uint32_t baudrate = F_CPU/2; baudrate /= BAUD; baudrate -= 1; return (uint16_t) baudrate;}
#if defined(_ATMEGA128_INSTANCE_H_)

void ClockPrescalerSelect(volatile uint8_t prescaler)
{
	dev_atmega128* device = dev();
	prescaler &= 0x7F;
	ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
	{
		device->cpu->xdiv.var = prescaler;         // Load divider with XDIVEN = 0
		device->cpu->xdiv.var = prescaler | (1 << XDIVEN); // Enable divider cleanly
	}
}

void MoveInterruptsToBoot(void)
{
	dev_atmega128* device = dev();
	ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
	{
		uint8_t base = device->cpu->mcucr.var & ~((1 << IVCE) | (1 << IVSEL));
		device->cpu->mcucr.var = base | (1 << IVCE);
		device->cpu->mcucr.var = base | (1 << IVSEL);
	}
}

#endif

/*******************************************************************/
/**************** Procedure and Function definition ****************/
/*******************************************************************/
inline uint8_t Msk_Pos(uint8_t Msk){
	uint8_t Pos = 0;
	if( Msk ){
		for( ; !(Msk & 1); Msk >>= 1, Pos++ );
	}
	return Pos;
}
/*** SUB Tools ***/
inline uint8_t _get_pos(uint8_t size_block, uint8_t block_n){
	return size_block * block_n;
}
inline uint8_t _var_mask(uint8_t var, uint8_t Msk){
	return (var & Msk);
}
inline uint8_t _var_imask(uint8_t var, uint8_t Msk){
	return (var & ~Msk);
}
inline uint8_t _size_to_block(uint8_t size_block){
	return (size_block >= BYTE_BITS) ? 0xFFU : ((1U << size_block) - 1);
}
inline uint8_t _block_to_size(uint8_t block) {
	return block ? ((unsigned int)BYTE_BITS - __builtin_clz(block)) : 0U;
}
inline uint8_t _get_mask(uint8_t size_block, uint8_t Pos){
	return _size_to_block(size_block) << Pos;
}
inline uint8_t _mask_pos(uint8_t Msk){
	return Msk ? (unsigned int)__builtin_ctz(Msk) : 0U;
}
inline uint8_t _mask_data(uint8_t Msk, uint8_t data){
	return _var_mask(data << _mask_pos(Msk), Msk);
}
// --- Generic helpers ---
inline uint8_t reg_get(uint8_t reg, uint8_t Msk){
	return _var_mask(reg, Msk) >> _mask_pos(Msk);
}

inline void reg_set(volatile uint8_t *reg, uint8_t Msk, uint8_t data){
	*reg = _var_imask(*reg, Msk) | _mask_data(Msk, data);
}
/*** Tools ***/
void set_reg(volatile uint8_t* reg, uint8_t hbits){
	*reg |= hbits;
}
void clear_reg(volatile uint8_t* reg, uint8_t hbits){
	*reg &= ~hbits;
}
inline uint8_t get_reg_Msk_Pos(uint8_t reg, uint8_t Msk, uint8_t Pos)
{
	return _var_mask(reg, Msk) >> Pos;
}
inline void write_reg_Msk_Pos(volatile uint8_t* reg, uint8_t Msk, uint8_t Pos, uint8_t data)
{
	uint8_t value = _var_imask(*reg, Msk);
	data = _var_mask((data << Pos), Msk); value |= data; *reg = value;
}
inline void set_reg_Msk_Pos(volatile uint8_t* reg, uint8_t Msk, uint8_t Pos, uint8_t data)
{
	data = _var_mask((data << Pos), Msk); clear_reg(reg, Msk); set_reg(reg, data);
}
uint8_t get_reg_Msk(uint8_t reg, uint8_t Msk)
{
	return get_reg_Msk_Pos(reg, Msk, _mask_pos(Msk));
}
void write_reg_Msk(volatile uint8_t* reg, uint8_t Msk, uint8_t data)
{
	write_reg_Msk_Pos(reg, Msk, _mask_pos(Msk), data);
}
void set_reg_Msk(volatile uint8_t* reg, uint8_t Msk, uint8_t data)
{
	set_reg_Msk_Pos(reg, Msk, _mask_pos(Msk), data);
}
uint8_t get_reg_block(uint8_t reg, uint8_t size_block, uint8_t Pos)
{
	return get_reg_Msk_Pos(reg, _get_mask(size_block, Pos), Pos);
}
void write_reg_block(volatile uint8_t* reg, uint8_t size_block, uint8_t Pos, uint8_t data)
{
	write_reg_Msk_Pos(reg, _get_mask(size_block, Pos), Pos, data);
}
void set_reg_block(volatile uint8_t* reg, uint8_t size_block, uint8_t Pos, uint8_t data)
{
	set_reg_Msk_Pos(reg, _get_mask(size_block, Pos), Pos, data);
}
uint8_t get_bit_block(volatile uint8_t* reg, uint8_t size_block, uint8_t Pos)
{
	uint16_t n = Pos / BYTE_BITS; Pos = Pos % BYTE_BITS;
	return get_reg_Msk_Pos((uint8_t)*(reg + n), _get_mask(size_block, Pos), Pos);
}
void set_bit_block(volatile uint8_t* reg, uint8_t size_block, uint8_t Pos, uint8_t data)
{
	uint16_t n = Pos / BYTE_BITS; Pos = Pos % BYTE_BITS;
	set_reg_Msk_Pos((reg + n), _get_mask(size_block, Pos), Pos, data);
}

/****************************************/
// UNUSED
void Atmega128SetRegBits( uint8_t* reg, uint8_t n_bits, ... )
{
	uint8_t i;
	if(n_bits > 0 && n_bits <= BYTE_BITS){ // Filter input
		va_list list;
		va_start(list, n_bits);
		for(i = 0; i < n_bits; i++){
			*reg |= (uint8_t)(1 << va_arg(list, int));
		}
		va_end(list);
	}
}
void Atmega128ResetRegBits( uint8_t* reg, uint8_t n_bits, ... )
{
	uint8_t i;
	if(n_bits > 0 && n_bits <= BYTE_BITS){ // Filter input
		va_list list;
		va_start(list, n_bits);
		for(i = 0; i < n_bits; i++){
			*reg &= (uint8_t)~(1 << va_arg(list, int));
		}
		va_end(list);
	}
}
/*** NULL Check ***/
int isPtrNull(void* ptr) {
	return ptr ? 0 : 1; // Returns 1 if NULL, 0 otherwise
}
int isCharPtrFlush(void* ptr) {
	if (ptr == NULL) return 1;
	// Cast the void pointer to a char pointer to dereference it
	return *((unsigned char*)ptr) ? 0 : 1; // Returns 1 if '\0', 0 otherwise
}
/*** Fall Threw Delay ***/
int ftdelayCycles( uint8_t lock_ID, unsigned int n_cycle ) {
	int ret = 0;
	if( ft_Delay_Lock[lock_ID] != lock_ID) {
		ft_Delay_Lock[lock_ID] = lock_ID;
		ftCounter[lock_ID] = n_cycle;
		}else{
		if( ftCounter[lock_ID]-- );else{ ft_Delay_Lock[lock_ID] = 0; ret = 1; }
	}
	return ret;
}
void ftdelayReset(uint8_t ID) {
	ft_Delay_Lock[ID] = 0;
	ftCounter[ID] = 0;
}

/******
n = bit_n/32; bit_n = bit_n - (n * 32); -> bit_n = bit_n % 32;
(a+b)/a = a/a + b/a = 1 + b/a
a/b/c/d/e = a/(b*c*d*e)
*******/

/*** EOF ***/

