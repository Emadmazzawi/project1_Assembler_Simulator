#define _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_DEPRECATE

#include <stdio.h>
#include <stdlib.h>
#include <inttypes.h>



#define DISK_CYCLES 1024
#define SECTOR_SIZE 128
#define REG_NUM 16
#define INSTRUCTION_MEMORY_SIZE 4096
#define DATA_SIZE 4096
#define DISK_SIZE 16383
#define IMM 1
#define ra 15
#define X_MONITOR 256
#define Y_MONITOR 256
enum args_of_files {
	MEMIN = 1,
	DISKIN,
	IRQ2IN,
	MEMOUT,
	REGOUT,
	TRACE,
	HWREGTRACE,
	CYCLES,
	LEDS,
	DISPLAY7SEG,
	DISKOUT,
	MONITOR,
	MONITOR_YUV
};

void CopyRegisters();
void file_opening_check(FILE* file, char filename[]);
char* get_IO_reg_name(int IORegisterNum);
void writePixel();
void read_from_disk();
void write_to_disk();
int get_IO_reg(int IORegisterNum);
void set_IO_reg(int IORegisterNum, int value);
void monitorInitializer();
void write_to_Monitor(char monitorFileName[], char monitorYuvFileName[]);
void file_opening_check(FILE* file, char filename[]);
void write_to_cycles(char filename[]);
void read_in_hex(char filename[], int hex_out[], int size);
void write_in_hex(char filename[], int inArray[], int size);
void write_to_trace(int lastPC, int registers[], int instruction);
void write_to_display7seg(char filename[], int display7seg_status);
void write_to_Hwregtrace(char filename[], int cycle, char RW[], int IORegNum, int data);




FILE* traceFile;
FILE* irq2in;

int Registers[REG_NUM] = { 0 };
int Copy_of_registers[REG_NUM];
char irq_enable = 0;
char irq_status = 0;
int irq_handler = 0;
int irq_return = 0;
int leds = 0;
int display7seg;
int taken = 0;
char timer_enable = 0;
int timer_current = 0;
int timer_max = 0;
char disk_cmd = 0;
char disk_sector = 0;
int disk_buffer = 0;
char disk_status = 0;
char monitor_cmd = 0;
int x_monitor = 0;
int y_monitor = 0;
unsigned char monitor_data = 0;
int current_disk__cycle;
char* hwregtrace_file_name;
char* leds_file_name;                     
void (*OpcodeMap[22])(int, int, int);
unsigned int irq2stopCycles;
int PC = 0;
int Cycle = 0;
int instruction_memory[INSTRUCTION_MEMORY_SIZE];
int memory[DATA_SIZE];
int Disk[DISK_SIZE];
char flag_for_Exit = 0;
unsigned int irq2_stop_cycles;
char interrupted = 0;
char reset_irq2_status = 0;
char irq2_intterupt = 0;
char irq_enable;
char irq_status;
int irq_handler;
int irq_return;
char timer_enable;
int timer_max;
int timer_current;
char* hwregtrace_file_name;
char* leds_file_name; 
char* display7seg_file_name;
int irq_return;
unsigned char monitor[256 * 256] = { 0 };
int Monitor[X_MONITOR][Y_MONITOR];
int current_disk_Cycle;
char disk_cmd;
char disk_status;

int check_if_source_operand(int currentopcode);
int check_if_source_operand(int currentopcode) {
	if (currentopcode > 9 && currentopcode < 17) {
		return 1;
	}
	return 0;
}


int check_if_imm_type(int currentopcode, int rd, int rs, int rt);
int check_if_imm_type(int currentopcode, int rd, int rs, int rt) {//0 if not an imm type 1 else
	if (rs == 1) {
		return 1;
	}
	if (rt == 1) {
		return 2;
	}
	if (rd == 1 && check_if_source_operand(currentopcode)) {
		return 3;
	}
	return 0;
}

void get_irq2_stop_cycle() {
	char error = fscanf(irq2in, "%d", &irq2_stop_cycles);
	if (EOF == error)
	{
		rewind(irq2in);
	}
}
void cycle_incremenation() {

	Cycle++;
	if (irq2_intterupt)
	{
		irq_status |= 0b100; 
		irq2_intterupt = 0;
	}

	if (timer_enable)
	{
		if (timer_current == timer_max)
		{
			irq_status |= 0b001; 
			timer_current = 0;
		}
		else
		{
			timer_current++;
		}

	}

	if (Cycle == irq2_stop_cycles)
	{
		irq2_intterupt = 1;
		get_irq2_stop_cycle();
	}

	if (Cycle == (current_disk_Cycle + DISK_CYCLES))
	{
		if (1 == disk_cmd)
		{
			read_from_disk();
		}
		else if (2 == disk_cmd)
		{
			write_to_disk();
		}
		disk_cmd = 0;
		disk_status = 0;
		irq_status |= 0b010;
	}
}

void incremenation() {

	PC++;
	cycle_incremenation();

}

void extract_imm()
{
	incremenation();
	int flag_for_sign = (instruction_memory[PC] & 0x80000) >> 19;
	if (flag_for_sign)
	{
		Registers[IMM] = -((instruction_memory[PC] ^ 0xFFFFF) + 1);
	}
	else
	{
		Registers[IMM] = instruction_memory[PC];
	}
}

void start_op(int rd, int rs, int rt)
{
	if (1 == rs || 1 == rt || 1 == rd) {
		extract_imm();
	}
}

void stop_op(int rd, int rs, int rt)
{
	if (0 == rd)
	{
		Registers[0] = 0;
	}
	incremenation();
}

void nonAssignStart(int rd, int rs, int rt)
{
	if (1 == rd || 1 == rs || 1 == rt)
	{
		extract_imm();
	}
}

void jump_to_reg(int reg)
{
	PC = Registers[reg] & 0x3FF;

	cycle_incremenation();
}

void add(int rd, int rs, int rt)
{
	start_op(rd, rs, rt);
	Registers[rd] = Registers[rs] + Registers[rt];
	stop_op(rd, rs, rt);
}

void sub(int rd, int rs, int rt)
{
	start_op(rd, rs, rt);
	Registers[rd] = Registers[rs] - Registers[rt];
	stop_op(rd, rs, rt);
}

void and (int rd, int rs, int rt)
{
	start_op(rd, rs, rt);
	Registers[rd] = Registers[rs] & Registers[rt];
	stop_op(rd, rs, rt);
}

void or (int rd, int rs, int rt)
{

	start_op(rd, rs, rt);
	Registers[rd] = Registers[rs] | Registers[rt];
	stop_op(rd, rs, rt);
}

void xor (int rd, int rs, int rt)
{

	start_op(rd, rs, rt);
	Registers[rd] = Registers[rs] ^ Registers[rt];
	stop_op(rd, rs, rt);
}
void mul(int rd, int rs, int rt)
{

	start_op(rd, rs, rt);
	Registers[rd] = Registers[rs] * Registers[rt];
	stop_op(rd, rs, rt);
}

void sll(int rd, int rs, int rt)
{
	start_op(rd, rs, rt);
	Registers[rd] = (unsigned)Registers[rs] << Registers[rt];
	stop_op(rd, rs, rt);
}

void sra(int rd, int rs, int rt)
{
	start_op(rd, rs, rt);
	Registers[rd] = Registers[rs] >> Registers[rt];
	stop_op(rd, rs, rt);
}

void srl(int rd, int rs, int rt)
{
	start_op(rd, rs, rt);
	Registers[rd] = (unsigned)Registers[rs] >> Registers[rt];
	stop_op(rd, rs, rt);
}

void beq(int rd, int rs, int rt)
{
	nonAssignStart(rd, rs, rt);
	if (Registers[rs] == Registers[rt])
	{
		jump_to_reg(rd);
	}
	else
	{
		incremenation();
	}
}

void bne(int rd, int rs, int rt)
{
	nonAssignStart(rd, rs, rt);
	if (Registers[rs] != Registers[rt])
	{
		jump_to_reg(rd);
	}
	else
	{
		incremenation();
	}
}

void blt(int rd, int rs, int rt)
{
	nonAssignStart(rd, rs, rt);
	if (Registers[rs] < Registers[rt])
	{
		jump_to_reg(rd);
	}
	else
	{
		incremenation();
	}
}

void bgt(int rd, int rs, int rt)
{
	nonAssignStart(rd, rs, rt);
	if (Registers[rs] > Registers[rt])
	{
		jump_to_reg(rd);
	}
	else
	{
		incremenation();
	}
}

void ble(int rd, int rs, int rt)
{
	nonAssignStart(rd, rs, rt);
	if (Registers[rs] <= Registers[rt])
	{
		jump_to_reg(rd);
	}
	else
	{
		incremenation();
	}
}

void bge(int rd, int rs, int rt)
{
	nonAssignStart(rd, rs, rt);
	if (Registers[rs] >= Registers[rt])
	{
		jump_to_reg(rd);
	}
	else
	{
		incremenation();
	}
}

void jal(int rd, int rs, int rt)
{
	if (1 == rd)
	{
		extract_imm();
	}
	Registers[ra] = PC + 1;
	jump_to_reg(rd);

}

void lw(int rd, int rs, int rt)
{
	start_op(rd, rs, rt);
	Registers[rd] = memory[Registers[rs] + Registers[rt]];
	stop_op(rd, rs, rt);
}

void sw(int rd, int rs, int rt)
{
	nonAssignStart(rd, rs, rt);
	memory[Registers[rs] + Registers[rt]] = Registers[rd];
	incremenation();
}

void reti(int rd, int rs, int rt)
{
	PC = irq_return & 0x3FF;
	interrupted = 0;
	cycle_incremenation();
}

void in(int rd, int rs, int rt)
{
	start_op(rd, rs, rt);
	Registers[rd] = get_IO_reg(Registers[rs] + Registers[rt]);
	stop_op(rd, rs, rt);
}

void out(int rd, int rs, int rt)
{
	nonAssignStart(rd, rs, rt);
	set_IO_reg(Registers[rs] + Registers[rt], Registers[rd]);
	incremenation();
}

void halt(int rd, int rs, int rt)
{
	cycle_incremenation();
	flag_for_Exit = 1;
}

void(*OpcodeMap[22])(int, int, int) = {
	add,
	sub,
	and,
	or ,
	xor,
	mul,
	sll,
	sra,
	srl,
	beq,
	bne,
	blt,
	bgt,
	ble,
	bge,
	jal,
	lw,
	sw,
	reti,
	in,
	out,
	halt
};

void write_to_leds(char filename[], int led_status)
{
	FILE* file = fopen(filename, "a");

	file_opening_check(file, filename);

	fprintf(file, "%d %08X", Cycle, led_status);

	fprintf(file, "\n");
	fclose(file);
}
void write_to_display7seg(char filename[], int display7seg_status)
{

	FILE* file = fopen(filename, "a");

	file_opening_check(file, filename);

	fprintf(file, "%d %08X", Cycle, display7seg_status);

	fprintf(file, "\n");
	fclose(file);
}

void write_to_Hwregtrace(char filename[], int cycle, char RW[], int IORegNum, int data)
{
	char* name = get_IO_reg_name(IORegNum);
	FILE* file = fopen(filename, "a");

	fprintf(file, "%d %s %s %08X", cycle, RW, name, data);

	fprintf(file, "\n");
	fclose(file);
}


int get_IO_reg(int IORegisterNum)
{
	int retVal;
	switch (IORegisterNum)
	{
	case 0:
		retVal = (irq_enable & 0b001) ? 1 : 0;
		break;
	case 1:
		retVal = (irq_enable & 0b010) ? 1 : 0;
		break;
	case 2:
		retVal = (irq_enable & 0b100) ? 1 : 0;
		break;
	case 3:
		retVal = (irq_status & 0b001) ? 1 : 0;
		break;
	case 4:
		retVal = (irq_status & 0b010) ? 1 : 0;
		break;
	case 5:
		retVal = (irq_status & 0b100) ? 1 : 0;
		break;
	case 6:
		retVal = irq_handler & 0x3FF;
		break;
	case 7:
		retVal = irq_return & 0x3FF;
		break;
	case 8:
		retVal = Cycle;
		break;
	case 9:
		retVal = leds;
		break;
	case 10:
		retVal = display7seg;
		break;
	case 11:
		retVal = timer_enable & 1;
		break;
	case 12:
		retVal = timer_current;
		break;
	case 13:
		retVal = timer_max;
		break;
	case 14:
		retVal = disk_cmd & 0b11;
		break;
	case 15:
		retVal = disk_sector & 0xBF;
		break;
	case 16:
		retVal = disk_buffer & 0xFFF;
		break;
	case 17:
		retVal = disk_status & 0b1;
		break;
	case 18:
		retVal = taken;
	case 19:
		retVal = taken;
	case 20:
		retVal = x_monitor & 0x1FF;
		retVal = y_monitor & 0x1FF;
		break;
	case 21:
		retVal = monitor_data;
		break;
	case 22:
		retVal = 0; 
		break;
	default:
		printf("Attempt to access unrecognized IO register");
		exit(1);
		return -1;
	}
	write_to_Hwregtrace(hwregtrace_file_name, Cycle, "READ", IORegisterNum, retVal);
	return retVal;
}


void set_IO_reg(int IORegisterNum, int value)
{
	switch (IORegisterNum)
	{
	case 0:
		irq_enable = (0 == value) ? (irq_enable & 0b110) : (irq_enable | 0b001);
		break;
	case 1:
		irq_enable = (0 == value) ? (irq_enable & 0b101) : (irq_enable | 0b010);
		break;
	case 2:
		irq_enable = (0 == value) ? (irq_enable & 0b011) : (irq_enable | 0b100);
		break;
	case 3:
		irq_status = (0 == value) ? (irq_enable & 0b110) : (irq_enable | 0b001);
		break;
	case 4:
		irq_status = (0 == value) ? (irq_enable & 0b101) : (irq_enable | 0b010);
		break;
	case 5:
		irq_status = (0 == value) ? (irq_enable & 0b011) : (irq_enable | 0b100);
		break;
	case 6:
		irq_handler = value & 0x3FF;
		break;
	case 7:
		irq_return = value & 0x3FF;
		break;
	case 8:
		break;
	case 9:
		leds = value;
		write_to_leds(leds_file_name, value);
		break;
	case 10:
		
		write_to_display7seg(display7seg_file_name, value);
		break;
	case 11:
		timer_enable = value & 0b1;
		break;
	case 12:
		timer_current = value;
		break;
	case 13:
		timer_max = value;
		break;
	case 14:
		if (0 == disk_cmd) 
		{
			disk_cmd = value & 0b11;
			if ((1 == disk_cmd) | (2 == disk_cmd))
			{
				disk_status = 1;
				current_disk_Cycle = Cycle;
			}
		}
		break;
	case 15:
		disk_sector = value & 0xBF;
		break;
	case 16:
		disk_buffer = value & 0xFFF;
		break;
	case 17:
		disk_status = value & 0b1;
		break;
	case 18:
		taken = value;
		break;
	case 19:
		taken = value;
		break;
	case 20:
		x_monitor = value & 0x1FF;
		y_monitor = value & 0x1FF;
		break;
	case 21:
		monitor_data = value & 0xFF;
		break;
	case 22:
		monitor_cmd = value & 0b1;
		writePixel();
		break;
	default:
		printf("Attempt to access unrecognized IO register");
		exit(1);
		return;
	}
	write_to_Hwregtrace(hwregtrace_file_name, Cycle, "WRITE", IORegisterNum, value);
}

char* get_IO_reg_name(int IORegisterNum)
{
	switch (IORegisterNum)
	{
	case 0:
		return "irq0enable";
	case 1:
		return "irq1enable";
	case 2:
		return "irq2enable";
	case 3:
		return "irq0status";
	case 4:
		return "irq1status";
	case 5:
		return "irq2status";
	case 6:
		return "irqhandler";
	case 7:
		return "irqreturn";
	case 8:
		return "clks";
	case 9:
		return "leds";
	case 10:
		return "display7seg";
	case 11:
		return "timerenable";
	case 12:
		return "timercurrent";
	case 13:
		return "timermax";
	case 14:
		return "diskcmd";
	case 15:
		return "disksector";
	case 16:
		return "diskbuffer";
	case 17:
		return "diskstatus";
	case 18:
		return "reserved";
	case 19:
		return "reserved";
	case 20:
		return "monitoraddr";
	case 21:
		return "monitordata";
	case 22:
		return "monitorcmd";
	default:
		printf("Attempt to access unrecognized IO register");
		exit(1);
		return "1";
	}

}

void writePixel() {
	Monitor[x_monitor][y_monitor] = monitor_data;
}

void monitorInitializer()
{
	for (int i = 0; i < X_MONITOR; i++)
	{
		for (int j = 0; j < Y_MONITOR; j++)
		{
			Monitor[i][j] = 0;
		}
	}
}

void write_to_Monitor(char monitorFileName[], char monitorYuvFileName[])
{
	FILE* monitorFile = fopen(monitorFileName, "w");
	FILE* monitorYuvFile = fopen(monitorYuvFileName, "wb");

	file_opening_check(monitorFile, monitorFileName);
	file_opening_check(monitorYuvFile, monitorFileName);
	int c = 0;
	for (int i = 0; i < Y_MONITOR; i++)
	{
		for (int j = 0; j < X_MONITOR; j++)
		{
			fprintf(monitorFile, "%02X\n", Monitor[j][i]);
			monitor[c] = Monitor[j][i];
			c++;
		}
	}
	fwrite(monitor, 1, 256 * 256, monitorYuvFile);

	fclose(monitorFile);
	fclose(monitorYuvFile);
}

void read_from_disk()
{
	int disk_Sector_p = disk_sector * SECTOR_SIZE;
	int i = 0;
	while (i < SECTOR_SIZE)
	{
		memory[disk_buffer + i] = Disk[disk_Sector_p + i];
		i++;
	}
}

void write_to_disk()
{
	int disk_Sector_P = disk_sector * SECTOR_SIZE;
	int i = 0;

	while (i < SECTOR_SIZE)
	{
		Disk[disk_Sector_P + i] = memory[disk_buffer + i];
		i++;
	}
}

void CopyRegisters()
{
	for (int i = 0; i < REG_NUM; i++)
	{
		Copy_of_registers[i] = Registers[i];
	}
}

void file_opening_check(FILE* file, char filename[])
{
	if (NULL == file) {
		printf("Error opening file %s!\n", filename);
		exit(1);
	}
}

void read_in_hex(char filename[], int hex_out[], int size)
{
	unsigned int memory;
	FILE* file = fopen(filename, "r");

	file_opening_check(file, filename);

	int i = 0;
	while (i < size && fscanf(file, "%x", &memory) != EOF)
	{
		hex_out[i] = memory;
		i++;
	}

	while (i < size) {
		hex_out[i] = 0;
		i++;
	}

	fclose(file);
}
void write_to_cycles(char filename[])
{
	FILE* file = fopen(filename, "w");

	file_opening_check(file, filename);

	fprintf(file, "%d", Cycle);

}

void write_in_hex(char filename[], int hex_arr[], int size)
{
	FILE* file = fopen(filename, "w");

	file_opening_check(file, filename);

	for (int i = 0; i < size; i++)
	{
		if (size == REG_NUM) {
			if (i == 0 || i == 1)
				continue;
		}
		fprintf(file, "%08X\n", hex_arr[i]);
	}
}


void write_to_trace(int lastPC, int registers[], int instruction)
{
	fprintf(traceFile, "%03X %05X", lastPC, instruction);
	for (int i = 0; i < REG_NUM; i++)
	{
		fprintf(traceFile, " %08X", registers[i]);
	}

	fprintf(traceFile, "\n");
}

int main(int argc, char* argv[])
{
	read_in_hex(argv[MEMIN], instruction_memory, INSTRUCTION_MEMORY_SIZE);
	read_in_hex(argv[DISKIN], Disk, DISK_SIZE);
	leds_file_name = argv[LEDS];
	display7seg_file_name = argv[DISPLAY7SEG];
	hwregtrace_file_name = argv[HWREGTRACE];
	monitorInitializer();
	traceFile = fopen(argv[TRACE], "w");
	file_opening_check(traceFile, argv[TRACE]);
	irq2in = fopen(argv[IRQ2IN], "r");
	file_opening_check(irq2in, argv[IRQ2IN]);
	get_irq2_stop_cycle();

	int asm_op_num = 0;
	while (!flag_for_Exit) {
		if (irq_enable & irq_status && !interrupted)
		{
			irq_return = PC;
			PC = irq_handler;
			interrupted = 1;
		}
		int lastPC = PC;
		CopyRegisters();
		int currentInstruction = instruction_memory[PC];
		int currentOpCode = (currentInstruction & 0xFF000) >> 12;
		int rd = (currentInstruction & 0xF00) >> 8;
		int rs = (currentInstruction & 0xF0) >> 4;
		int rt = (currentInstruction & 0xF);
		OpcodeMap[currentOpCode](rd, rs, rt);
		Copy_of_registers[1] = Registers[1];
		write_to_trace(lastPC, Copy_of_registers, currentInstruction);

		asm_op_num++;
		if (currentInstruction == 0x00000)
		{
			flag_for_Exit = 1;
		}
	}

	write_in_hex(argv[MEMOUT], memory, DATA_SIZE);
	write_in_hex(argv[REGOUT], Registers, REG_NUM);
	write_in_hex(argv[DISKOUT], Disk, DISK_SIZE);
	write_to_cycles(argv[CYCLES]);
	write_to_Monitor(argv[MONITOR], argv[MONITOR_YUV]);

	fclose(irq2in);
	fclose(traceFile);

	return 0;
}