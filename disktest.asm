.word 0x100 0
add $t0, $zero , $imm , 0               # Initialize $t0 = 0
add $s0, $zero, $zero, 0                # Initialize loop counter $s2 = 0
add $t1 , $zero, $imm, 1000             # Initialize $t1 = 1000 (base address)
add $a0, $zero,$imm,7                   # Set $a0 = 7 (upper bound for loop)
add $gp, $zero, $imm, 128               # Initialize global pointer $gp = 128
sll $sp, $t1, $imm, 8                   # Set stack pointer $sp = 1 << 8 = 256
add $sp,$sp,$imm,-1                     # Adjust stack pointer $sp -= 1
out $t0, $zero, $imm, 17                # Output command: set disk status to free
jal $ra, $imm, $zero, return_add         # Jump to `return_add` subroutine
halt $zero, $zero, $zero, 0             # Halt execution
return_add:
sw $ra,$sp,$zero,0                  # Store return address on stack
main: 
bgt $imm, $s0, $a0, disk_read       # If $s2 > $a0, jump to L0 (end of loop)
mul $t2, $s0,$gp,0                  # Calculate offset: $t2 = $s2 * 128
add $t1 , $zero, $imm, 1000         # Reinitialize $t1 = 1000
add $t1,$t1,$t2,0                   # Update $t1 = 1000 + 128 * $s2
out $t1, $zero, $imm, 16            # Set disk buffer to point to $t1 in RAM
out $s0, $zero, $imm, 15            # Set disk sector to $s2
add $t0, $zero, $imm, 1             # Set $t0 = 1 (disk read command)
jal $ra,$imm,$zero, disk_status     # Jump to Loop to check disk status
out $t0, $zero, $imm , 14          
add $t0, $zero , $zero, 0           # Reset $t0 = 0
add $s0,$s0,$imm,1                  # Increment loop counter $s0
beq $imm, $zero,$zero,main          # Loop back to continue reading
disk_status:
in $s1, $zero, $imm, 17            
beq $ra, $zero, $s1, 0             
beq $imm,$zero,$zero,disk_status   # Otherwise, wait in loop
disk_read:
add $t1, $zero, $imm, 1000         # Reinitialize $t1 = 1000
out $t1, $zero, $imm, 16           # Set disk buffer to point to $t1 in RAM
add $s2 , $zero, $imm, 128         # Set $s0 = 128 (loop bound for L1)
add $s1, $zero, $imm, 8            # Set $s1 = 8 (loop bound for L2)
add $t0 , $zero, $imm, -1          # Initialize $t0 = -1 (loop index)
outer_loop:
add $t2, $zero, $imm, 1            # Initialize $t2 = 1 (inner loop index)
add $t0 , $t0, $imm, 1             # Increment loop index $t0
lw $a0, $t0, $imm, 1000            # Load word from memory at $t0+1000 into $a0
bge $imm , $t0 , $s2 ,end          # If $t0 >= $s0, jump to end
inner_loop:
bge $imm , $t2 , $s1, outer_loop   # If $t2 >= $s1, jump to L1
mul $t1, $t2, $imm, 128            # Compute $t1 = $t2 * 128
add $t1, $t1, $t0, 0               # Update $t1 = $t2 * 128 + $t0
lw $a1, $t1, $imm, 1000            # Load word from memory at $t1+1000 into $a1
add $a0,$a0,$a1, 0                 # Add $a1 to $a0
sw $a0, $t0, $imm, 1000            # Store result back to memory at $t0+1000
add $t2, $t2, $imm, 1              # Increment inner loop index $t2
beq $imm, $zero, $zero, inner_loop # Loop back to continue adding
end:
add $t0, $zero , $imm , 0          # Reset $t0 = 0
add $t1 , $zero, $imm, 1000        # Set $t1 = 1000 (base address)
out $t1, $zero, $imm, 16           # Set disk buffer to point to $t1 in RAM
add $t0, $zero , $imm , 8          # Set $t0 = 8 (next disk sector)
out $t0, $zero, $imm, 15           # Set disk sector to 8
jal $ra,$imm,$zero, disk_status   # Jump to Loop to check disk status
add $t1 , $zero, $imm, 2           # Set $t1 = 2 (write command)
out $t1, $zero, $imm , 14          # Execute write command for sector 8
lw $ra,$sp,$zero,0                 # Load return address from stack
add $sp,$sp,$imm,1                 # Release stack space
beq $ra, $zero, $zero, 0           # Return to calling function