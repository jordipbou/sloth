extern int main(void);
extern void initialise_monitor_handles(void);

extern unsigned int _estack;
extern unsigned int _sidata;
extern unsigned int _sdata;
extern unsigned int _edata;
extern unsigned int _sbss;
extern unsigned int _ebss;

void
Reset_Handler(void);
void
Default_Handler(void);

__attribute__((section(".isr_vector"), used))
void (*const sloth_vector_table[])(void) = {
	(void (*)(void))&_estack,
	Reset_Handler,
	Default_Handler,
	Default_Handler,
	Default_Handler,
	Default_Handler,
	Default_Handler,
	Default_Handler,
	Default_Handler,
	Default_Handler,
	Default_Handler,
	Default_Handler,
	Default_Handler,
	Default_Handler,
	Default_Handler,
	Default_Handler,
};

void
Reset_Handler(void) {
	unsigned int* src = &_sidata;
	unsigned int* dst = &_sdata;

	while (dst < &_edata) *dst++ = *src++;
	dst = &_sbss;
	while (dst < &_ebss) *dst++ = 0;

	initialise_monitor_handles();
	(void)main();

	for (;;) {
	}
}

void
Default_Handler(void) {
	for (;;) {
	}
}
