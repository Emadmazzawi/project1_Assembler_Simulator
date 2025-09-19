
.word 0x100 5
.word 0x101 3
.word 0x102 1
.word 0x103 9
.word 0x104 8
.word 0x105 10
.word 0x106 12
.word 0x107 0
.word 0x108 2
.word 0x109 6
.word 0x10A 11
.word 0x10B 13
.word 0x10C 20
.word 0x10D 7
.word 0x10E 8
.word 0x10F 15

add $s0, $zero, $imm, 0x100       # $s0 = base address of the array
add $s1, $zero, $zero, 0          # Initialize the outer loop index i to 0
add $t0, $zero, $imm, 0x10F       # Set the total number of elements in the array (n) to 16 in $t0
loop1:
bge $imm, $s1, $t0, End           # Check if i >= n, if true, jump to End
add $s2, $zero, $zero, 0          # Initialize the inner loop index j to 0
loop2:
sub $t1, $t0, $s1, 0              # $t1 = n - 1 - i
bge $imm, $s2, $t1, plus          # Check if j >= n - 1 - i, if true, jump to plus
lw $t1, $s0, $s2, 0               # Load the current element arr[j] into $t1
add $t2, $s2, $imm, 1             # $t2 = j + 1
lw $t2, $s0, $t2, 0               # $t2 = arr[j + 1]
bge $imm, $t1, $t2, plusj         # if (arr[j] >= arr[j + 1]) jump to plusj
sw $t2, $s0, $s2, 0               # arr[j] = arr[j + 1]
add $t1, $s2, $imm, 1             # $t1 = j + 1
sw $t1, $s0, $t1, 0               # arr[j + 1] = arr[j]
plusj:
add $s2, $s2, $imm, 1             # j++
bge $imm, $zero,$zero, loop2      # continue inner loop if j < n - 1 - i
plusi:
add $s1, $s1, $imm, 1             # i++
bge $imm, $zero,$zero, loop1      # continue outer loop if i < n
End:
halt $zero, $zero, $zero, 0       # stop