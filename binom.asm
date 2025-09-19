.word 0x100 5                    # Reserve memory for n (5)
.word 0x101 2                    # Reserve memory for k (2)

add $sp, $zero, $imm, 1          # Set $sp to initial value (1)
sll $sp, $sp, $imm, 7            # Shift left $sp by 7 bits (equivalent to multiplying by 128)
lw $a0, $zero, $imm, 0x100       # Load n from memory address 0x100 into $a0
lw $a1, $zero, $imm, 0x101       # Load k from memory address 0x101 into $a1
jal $imm, $zero, $zero, binom    # Jump and link to binom function to calculate C(n, k)
sw $v0, $zero, $imm, 0x102       # Store the result (C(n, k)) in memory address 0x102
halt $zero, $zero, $zero, 0      # Halt the program execution
binom:                           
    sub $sp, $sp, $imm, 4        # Decrease stack pointer to make space for local variables
    sw $ra, $sp, $imm, 3         # Save the return address onto the stack
    sw $s0, $sp, $imm, 2         # Save $s0 (to hold C(n-1, k-1)) onto the stack
    sw $a1, $sp, $imm, 1         # Save k onto the stack
    sw $a0, $sp, $imm, 0         # Save n onto the stack
    beq $imm, $a0, $a1, L        # If n == k, jump to label L (result = 1)
    beq $imm, $a1, $zero, L      # If k == 0, jump to label L (result = 1)
    sub $a1, $a1, $imm, 1        # Decrement k by 1 (k = k - 1)
    sub $a0, $a0, $imm, 1        # Decrement n by 1 (n = n - 1)
    jal $imm, $zero, $zero, binom  
    add $s0, $v0, $zero, 0       # $s0 = C(n-1, k-1)
    add $a1, $a1, $imm, 1        # Increment k back to its original value
    jal $imm, $zero, $zero, binom # Recursive call to calculate C(n-1, k)
    add $v0, $s0, $v0, 0         # $v0 = C(n-1, k-1) + C(n-1, k)
    beq $imm, $zero, $zero, final # Jump to final cleanup code
L:
    add $v0, $zero, $imm, 1      # Set result to 1 (C(n, k) = 1)
final:                         
    lw $a0, $sp, $imm, 0         # Restore original value of n from the stack
    lw $a1, $sp, $imm, 1         # Restore original value of k from the stack
    lw $s0, $sp, $imm, 2         # Restore value of C(n-1, k-1) from the stack
    lw $ra, $sp, $imm, 3         # Restore return address from the stack
    add $sp, $sp, $imm, 4        # Pop 4 items from the stack
    beq $ra, $zero, $zero, 0     # Return address