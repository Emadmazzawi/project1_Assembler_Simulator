#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>

#define LABEL_LEN 	50
#define LINE_LEN 	500
#define MEMORY_SIZE_OF_opcodes 4096

typedef struct _command command, * Command;
typedef struct  _wordcmd  wordcmd, * WordCmd;
int getCommands(FILE* asmProg, Command cmds[], WordCmd wordCmds[], int* maxAddress, int* PC);
int writeToMemory(FILE* memFile, Command cmds[], WordCmd wordCmds[], int maxAddress, int PC);
void initMem(Command* cmds, WordCmd* wordCmds);
void freeMem(Command* cmds, WordCmd* wordCmds);
int getLabel(char line[], char label[]);
int isLineEmpty(const char line[]);
void removeSpaces(char str[]);
int isWordCmd(const char line[]);
int parseWordCmd(const char line[], WordCmd wordCmds[], int* maxAddress);
int parseCmd(const char line[], Command cmds[], WordCmd wordCmds[], int PC);
int toNumber(char number[]);
int getRegisterNum(const char reg[]);
int getOpCode(const char Op[]);
int labelToLine(Command cmds[], char label[], int maxPc);
int encodeCommand(Command cmd, Command cmds[], int* error, int maxPc, int* encmd1, int* encmd2);

struct _command {
	int PC;
	int labeled;
	int flag;
	char Label[LABEL_LEN];
	char imm[LABEL_LEN];
	char opCode[6];
	char rs[6];
	char rt[6];
	char rd[6];
};
struct _wordcmd {
	int data;
	int address;
	int valid;
};

int getRegisterNum(const char reg[]) {
	if (reg == NULL) {
		return -1;
	}if (!strcmp(reg, "$zero")) {
		return 0;
	}
	else if (!strcmp(reg, "$imm")) {
		return 1;
	}
	else if (!strcmp(reg, "$v0")) {
		return 2;
	}
	else if (!strcmp(reg, "$a0")) {
		return 3;
	}
	else if (!strcmp(reg, "$a1")) {
		return 4;
	}
	else if (!strcmp(reg, "$a2")) {
		return 5;
	}
	else if (!strcmp(reg, "$a3")) {
		return 6;
	}
	else if (!strcmp(reg, "$t0")) {
		return 7;
	}
	else if (!strcmp(reg, "$t1")) {
		return 8;
	}
	else if (!strcmp(reg, "$t2")) {
		return 9;
	}
	else if (!strcmp(reg, "$s0")) {
		return 10;
	}
	else if (!strcmp(reg, "$s1")) {
		return 11;
	}
	else if (!strcmp(reg, "$s2")) {
		return 12;
	}
	else if (!strcmp(reg, "$gp")) {
		return 13;
	}
	else if (!strcmp(reg, "$sp")) {
		return 14;
	}
	else if (!strcmp(reg, "$ra")) {
		return 15;
	}
	else {
		printf("%s is not a register\n", reg);
	}
	return -1;
}

int getOpCode(const char Op[]) {
	if (Op == NULL) {
		return -1;
	}
	if (!strcmp(Op, "add")) {
		return 0;
	}
	else if (!strcmp(Op, "sub")) {
		return 1;
	}
	else if (!strcmp(Op, "and")) {
		return 2;
	}
	else if (!strcmp(Op, "or")) {
		return 3;
	}
	else if (!strcmp(Op, "xor")) {
		return 4;
	}
	else if (!strcmp(Op, "mul")) {
		return 5;
	}
	else if (!strcmp(Op, "sll")) {
		return 6;
	}
	else if (!strcmp(Op, "sra")) {
		return 7;
	}
	else if (!strcmp(Op, "srl")) {
		return 8;
	}
	else if (!strcmp(Op, "beq")) {
		return 9;
	}
	else if (!strcmp(Op, "bne")) {
		return 10;
	}
	else if (!strcmp(Op, "blt")) {
		return 11;
	}
	else if (!strcmp(Op, "bgt")) {
		return 12;
	}
	else if (!strcmp(Op, "ble")) {
		return 13;
	}
	else if (!strcmp(Op, "bge")) {
		return 14;
	}
	else if (!strcmp(Op, "jal")) {
		return 15;
	}
	else if (!strcmp(Op, "lw")) {
		return 16;
	}
	else if (!strcmp(Op, "sw")) {
		return 17;
	}
	else if (!strcmp(Op, "reti")) {
		return 18;
	}
	else if (!strcmp(Op, "in")) {
		return 19;
	}
	else if (!strcmp(Op, "out")) {
		return 20;
	}
	else if (!strcmp(Op, "halt")) {
		return 21;
	}
	else {
		printf("%s is not a supported command\n", Op);
	}
	return -1;
}

void initMem(Command* cmds, WordCmd* wordCmds) {
	for (int i = 0; i < MEMORY_SIZE_OF_opcodes; i++) {
		wordCmds[i] = malloc(sizeof(struct _wordcmd));
		wordCmds[i]->valid = 0;
	}
	for (int i = 0; i < MEMORY_SIZE_OF_opcodes; i++) {
		cmds[i] = malloc(sizeof(struct _command));
		cmds[i]->flag = 0;
	}
}

void freeMem(Command* cmds, WordCmd* wordCmds) {
	for (int i = 0; i < MEMORY_SIZE_OF_opcodes; i++) {
		if (cmds && cmds[i]) free(cmds[i]);
	}
	for (int i = 0; i < MEMORY_SIZE_OF_opcodes; i++) {
		if (wordCmds && wordCmds[i]) free(wordCmds[i]);
	}
	if (cmds) free(cmds);
	if (wordCmds) free(wordCmds);
}

int getCommands(FILE* asmProg, Command cmds[], WordCmd wordCmds[], int* maxAddressfordata, int* PC) {
	char line[LINE_LEN];
	int labeled = 0;
	int error = 0;
	if (asmProg == NULL || cmds == NULL || wordCmds == NULL) {
		printf("ASM Error!\n");
		return 1;
	}
	while (!feof(asmProg) && fgets(line, LINE_LEN, asmProg)) {
		if (strstr(line, "#") != NULL) {//get rid of the comment
			strcpy(line, strtok(line, "#"));
		}
		if (!labeled) {
			cmds[*PC]->labeled = getLabel(line, cmds[*PC]->Label);
		}
		if (isLineEmpty(line)) {
			if (cmds[*PC]->labeled) {
				labeled = 1;
			}
			continue;
		}
		labeled = 0;
		if (isWordCmd(line)) {
			error = parseWordCmd(line, wordCmds, maxAddressfordata);
			if (error) printf("parseWordCmd\n");
		}
		else {
			error = parseCmd(line, cmds, wordCmds, *PC);
			if (cmds[*PC]->flag == 1) {
				*PC += 2;
			}
			else
				*PC += 1;
		}
		if (error) break;
	}
	return error;
}

int getLabel(char line[], char label[]) {
	if (strstr(line, ":") != NULL && ((strstr(line, "#") == NULL) || (strstr(line, "#") > strstr(line, ":")))) {
		strcpy(label, strtok(line, ":"));
		strcpy(line, (strtok(NULL, "")));//trim the label off the command
		removeSpaces(label);
		return 1;
	}
	return 0;
}

int isLineEmpty(const char line[]) {
	char cpy[LINE_LEN];
	strcpy(cpy, line);
	removeSpaces(cpy);
	return !(strcmp(cpy, ""));
}

void removeSpaces(char str[]) {
	char newStr[LINE_LEN];
	int i = 0, j = 0;
	while (str[i] != '\0') {
		while (isspace(str[i])) { i++; }
		newStr[j] = str[i];
		if (str[i] == '\0') break;
		i++; j++;
	}
	newStr[j] = str[i];
	strcpy(str, newStr);
}

int isWordCmd(const char line[]) {
	if (strstr(line, ".word") != NULL && strstr(line, ".word") > strstr(line, "#")) return 1;
	return 0;
}

int parseWordCmd(const char line[], WordCmd wordCmds[], int* maxAddress) {
	int data, address;
	char* token;
	strtok(line, " \t\r\n\f");
	token = strtok(NULL, " \t\r\n\f");
	if (token == NULL) {
		return 1;
	}
	address = toNumber(token);
	token = strtok(NULL, " \t\r\n\f");
	if (token == NULL) {
		return 1;
	}
	data = toNumber(token);
	if (address >= 0 && address < MEMORY_SIZE_OF_opcodes) {
		if (*maxAddress < address) {
			*maxAddress = address;
		}
		wordCmds[address]->valid = 1;
		wordCmds[address]->address = address;
		wordCmds[address]->data = data;
	}
	return 0;
}

int parseCmd(const char line[], Command cmds[], WordCmd wordCmds[], int PC) {
	char* args[5];
	int i = 0;
	args[i] = strtok(line, " \t\r\n\f,");
	for (i = 1; i < 5; i++) {
		args[i] = strtok(NULL, " \t\r\n\f,");
		if (args[i] == NULL) {
			printf("Line %d: Missing %dth argument\n", PC, i);
			return 1;
		}
	}
	strcpy(cmds[PC]->opCode, args[0]);
	strcpy(cmds[PC]->rd, args[1]);
	strcpy(cmds[PC]->rs, args[2]);
	strcpy(cmds[PC]->rt, args[3]);
	strcpy(cmds[PC]->imm, args[4]);
	if ((strcmp(cmds[PC]->rd, "$imm") != 0) && (strcmp(cmds[PC]->rs, "$imm") != 0) && (strcmp(cmds[PC]->rt, "$imm") != 0)) {
		cmds[PC]->flag = 0;
	}
	else {
		cmds[PC]->flag = 1;
	}
	return 0;
}

int toNumber(char number[]) {
	if (strstr(number, "0x") != NULL || strstr(number, "0X") != NULL)
		return strtol(number, NULL, 16) & 0xFFFFF;
	return strtol(number, NULL, 10) & 0xFFFFF;
}

int labelToLine(Command cmds[], char label[], int maxaddress) {
	int PC = 0;
	for (; PC < maxaddress; PC++) {
		if (cmds[PC]->labeled == 0) continue;
		if (strcmp(label, cmds[PC]->Label) == 0) break;
	}
	return PC;
}

int encodeCommand(Command cmd, Command cmds[], int* error, int maxPc, int* encmd1, int* encmd2) {
	int rd, rs, rt, imm, opCode;
	rd = getRegisterNum(cmd->rd);
	rs = getRegisterNum(cmd->rs);
	rt = getRegisterNum(cmd->rt);
	opCode = getOpCode(cmd->opCode);
	if (rd < 0 || rs < 0 || rt < 0 || opCode < 0) {// error encountered
		*error = 1;
		printf("Internal Error: Invalid Argument to translateCommand \n");
		return 0;
	}
	if ((cmd->imm[0] >= 'A' && cmd->imm[0] <= 'Z') || (cmd->imm[0] >= 'a' && cmd->imm[0] <= 'z')) {//if it's a label
		imm = labelToLine(cmds, cmd->imm, maxPc);
		if (imm >= MEMORY_SIZE_OF_opcodes) {
			printf("Line %d: Invalid Address\n", cmd->PC);
			*error = 1;
			return 0;
		}
	}
	else {
		imm = toNumber(cmd->imm);
	}
	imm = imm & 0xFFFFF;
	rd = (rd & 0xF) << 8;
	rs = (rs & 0xF) << 4;
	rt = (rt & 0xF);
	opCode = (opCode & 0xFF) << 12;
	if (cmd->flag == 1) {
		*encmd1 = opCode + rd + rs + rt;
		*encmd2 = imm;
	}
	else {
		*encmd1 = opCode + rd + rs + rt;
	}
}

int writeToMemory(FILE* CommandsFile, Command cmds[], WordCmd wordCmds[], int maxAddress, int PC) {
	if (cmds == NULL || wordCmds == NULL || CommandsFile == NULL) {
		return 1;
	}
	int i = 0;
	int j = 0;
	int enccmd1 = 0;
	int enccmd2 = 0;
	int error = 0;

	while (j < PC) {
		encodeCommand(cmds[j], cmds, &error, PC, &enccmd1, &enccmd2);
		if (error) return error;
		else {
			if (cmds[j]->flag == 1) {
				fprintf(CommandsFile, "%05X\n", enccmd1);
				fprintf(CommandsFile, "%05X\n", enccmd2);
				j = j + 2;
				enccmd1 = 0;
				enccmd2 = 0;
				continue;
			}
			if (cmds[j]->flag == 0) {
				fprintf(CommandsFile, "%05X\n", enccmd1);
				j = j + 1;
				enccmd1 = 0;
				enccmd2 = 0;
				continue;
			}
		}
	}
	for (i = PC; i <= maxAddress; i++) {
		if (wordCmds[i]->valid) {
			fprintf(CommandsFile, "%05X\n", wordCmds[i]->data);
			continue;
		}
		fprintf(CommandsFile, "00000\n");
	}
	return 0;
}

int main(int argc, char* argv[]) {
	Command* cmds = malloc(MEMORY_SIZE_OF_opcodes * sizeof(Command));
	WordCmd* wordCmds = malloc(MEMORY_SIZE_OF_opcodes * sizeof(WordCmd));
	initMem(cmds, wordCmds);
	int error;
	int maxAddress = 0;
	int maxPC = 0;
	FILE* asmcode = fopen(argv[1], "r");
	FILE* CommandsFile = fopen(argv[2], "w");
	error = getCommands(asmcode, cmds, wordCmds, &maxAddress, &maxPC);
	int PC = 0;
	if (!error) {
		error = writeToMemory(CommandsFile, cmds, wordCmds, maxAddress, maxPC);
	}
	if (asmcode) {
		fclose(asmcode);
	}
	freeMem(cmds, wordCmds);
	return 0;
}