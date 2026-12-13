.data
.align 2
var_0: .word 0
var_1: .word 0
var_2: .word 0
var_3: .word 0
var_4: .word 0
var_5: .word 0
var_6: .word 0
var_7: .word 0
var_8: .word 0
var_9: .word 0
var_10: .word 0
tmp_0: .word 0
tmp_1: .word 0
tmp_2: .word 0
tmp_3: .word 0
tmp_4: .word 0
tmp_5: .word 0
tmp_6: .word 0
tmp_7: .word 0
tmp_8: .word 0
tmp_9: .word 0
tmp_10: .word 0
tmp_11: .word 0
tmp_12: .word 0
tmp_13: .word 0
tmp_14: .word 0
tmp_15: .word 0
tmp_16: .word 0
str_0:
    .byte 67, 85, 84, 69, 32, 35, 32, 102, 105, 110, 97, 108, 32, 116, 101, 115
    .byte 116
    .byte 0
str_1:
    .byte 73, 110, 112, 117, 116, 32, 109, 117, 115, 116, 32, 98, 101, 32, 98, 101
    .byte 116, 119, 101, 101, 110, 32, 45, 53, 32, 97, 110, 100, 32, 53
    .byte 0
str_2:
    .byte 83, 117, 109
    .byte 0
str_3:
    .byte 73, 110, 116, 101, 114, 105, 111, 114, 32, 116, 101, 114, 109, 115
    .byte 0
str_4:
    .byte 66, 97, 99, 107, 119, 97, 114, 100, 32, 106, 117, 109, 112, 32, 99, 111
    .byte 117, 110, 116
    .byte 0
str_5:
    .byte 80, 65, 83, 83
    .byte 0
str_6:
    .byte 70, 65, 73, 76
    .byte 0

.text
.globl main
main:
    la a0, str_0
    li a7, 4
    ecall
    li a0, 10
    li a7, 11
    ecall
    li a7, 5
    ecall
    la t2, var_0
    sw a0, 0(t2)
    la t0, var_0
    lw t0, 0(t0)
    li t1, -5
    bge t0, t1, branch_next_2
    la t2, block_5
    jr t2
branch_next_2:
    la t0, var_0
    lw t0, 0(t0)
    li t1, 5
    bge t1, t0, branch_next_3
    la t2, block_6
    jr t2
branch_next_3:
    la t2, block_0
    jr t2
block_6:
block_5:
    la a0, str_1
    li a7, 4
    ecall
    li a0, 10
    li a7, 11
    ecall
    la t2, block_4
    jr t2
block_0:
    la t0, var_0
    lw t0, 0(t0)
    la t2, var_1
    sw t0, 0(t2)
    la t0, var_1
    lw t0, 0(t0)
    li t1, 0
    blt t0, t1, branch_next_11
    la t2, block_7
    jr t2
branch_next_11:
    li t0, 0
    la t1, var_1
    lw t1, 0(t1)
    sub t0, t0, t1
    la t2, tmp_0
    sw t0, 0(t2)
    la t0, tmp_0
    lw t0, 0(t0)
    la t2, var_1
    sw t0, 0(t2)
block_7:
    la t0, var_1
    lw t0, 0(t0)
    la t2, var_2
    sw t0, 0(t2)
    li t0, 0
    la t2, var_3
    sw t0, 0(t2)
    li t0, 0
    la t2, var_4
    sw t0, 0(t2)
block_8:
    la t0, var_2
    lw t0, 0(t0)
    li t1, 0
    blt t1, t0, branch_next_19
    la t2, block_9
    jr t2
branch_next_19:
    la t0, var_3
    lw t0, 0(t0)
    la t1, var_2
    lw t1, 0(t1)
    add t0, t0, t1
    la t2, tmp_1
    sw t0, 0(t2)
    la t0, tmp_1
    lw t0, 0(t0)
    la t2, var_3
    sw t0, 0(t2)
    la t0, var_2
    lw t0, 0(t0)
    la t1, var_1
    lw t1, 0(t1)
    blt t0, t1, branch_next_22
    la t2, block_10
    jr t2
branch_next_22:
    la t0, var_2
    lw t0, 0(t0)
    li t1, 2
    bge t0, t1, branch_next_23
    la t2, block_11
    jr t2
branch_next_23:
    la t0, var_4
    lw t0, 0(t0)
    li t1, 1
    add t0, t0, t1
    la t2, tmp_2
    sw t0, 0(t2)
    la t0, tmp_2
    lw t0, 0(t0)
    la t2, var_4
    sw t0, 0(t2)
block_11:
block_10:
    la t0, var_2
    lw t0, 0(t0)
    li t1, 1
    sub t0, t0, t1
    la t2, tmp_3
    sw t0, 0(t2)
    la t0, tmp_3
    lw t0, 0(t0)
    la t2, var_2
    sw t0, 0(t2)
    la t2, block_8
    jr t2
block_9:
    la t0, var_1
    lw t0, 0(t0)
    li t1, 1
    add t0, t0, t1
    la t2, tmp_4
    sw t0, 0(t2)
    la t0, tmp_4
    lw t0, 0(t0)
    la t2, var_5
    sw t0, 0(t2)
    la t0, var_1
    lw t0, 0(t0)
    la t1, var_5
    lw t1, 0(t1)
    mul t0, t0, t1
    la t2, tmp_5
    sw t0, 0(t2)
    la t0, tmp_5
    lw t0, 0(t0)
    li t1, 2
    div t0, t0, t1
    la t2, tmp_6
    sw t0, 0(t2)
    la t0, tmp_6
    lw t0, 0(t0)
    la t2, var_6
    sw t0, 0(t2)
    la t0, var_3
    lw t0, 0(t0)
    la t1, var_6
    lw t1, 0(t1)
    bne t0, t1, branch_next_37
    la t2, block_12
    jr t2
branch_next_37:
    la t2, block_3
    jr t2
block_12:
    li t0, 0
    la t2, var_7
    sw t0, 0(t2)
    la t0, var_1
    lw t0, 0(t0)
    li t1, 2
    blt t1, t0, branch_next_41
    la t2, block_13
    jr t2
branch_next_41:
    la t0, var_1
    lw t0, 0(t0)
    li t1, 2
    sub t0, t0, t1
    la t2, tmp_7
    sw t0, 0(t2)
    la t0, tmp_7
    lw t0, 0(t0)
    la t2, var_7
    sw t0, 0(t2)
block_13:
    la t0, var_4
    lw t0, 0(t0)
    la t1, var_7
    lw t1, 0(t1)
    bne t0, t1, branch_next_45
    la t2, block_14
    jr t2
branch_next_45:
    la t2, block_3
    jr t2
block_14:
    li t0, 0
    la t2, var_8
    sw t0, 0(t2)
block_1:
    la t0, var_8
    lw t0, 0(t0)
    li t1, 1
    add t0, t0, t1
    la t2, tmp_8
    sw t0, 0(t2)
    la t0, tmp_8
    lw t0, 0(t0)
    la t2, var_8
    sw t0, 0(t2)
    la t0, var_8
    lw t0, 0(t0)
    li t1, 2
    blt t0, t1, branch_next_52
    la t2, block_15
    jr t2
branch_next_52:
    la t2, block_1
    jr t2
block_15:
    la t0, var_8
    lw t0, 0(t0)
    li t1, 2
    beq t0, t1, branch_next_55
    la t2, block_16
    jr t2
branch_next_55:
    la t2, block_2
    jr t2
block_16:
    la t2, block_3
    jr t2
    li t0, 99
    la t2, var_9
    sw t0, 0(t2)
block_2:
    la t0, var_9
    lw t0, 0(t0)
    li t1, 0
    bne t0, t1, branch_next_61
    la t2, block_17
    jr t2
branch_next_61:
    la t2, block_3
    jr t2
block_17:
    li t0, 3
    li t1, 4
    mul t0, t0, t1
    la t2, tmp_9
    sw t0, 0(t2)
    li t0, 2
    la t1, tmp_9
    lw t1, 0(t1)
    add t0, t0, t1
    la t2, tmp_10
    sw t0, 0(t2)
    la t0, tmp_10
    lw t0, 0(t0)
    li t1, 14
    bne t0, t1, branch_next_66
    la t2, block_18
    jr t2
branch_next_66:
    la t2, block_3
    jr t2
block_18:
    li t0, 8
    li t1, 3
    sub t0, t0, t1
    la t2, tmp_11
    sw t0, 0(t2)
    la t0, tmp_11
    lw t0, 0(t0)
    li t1, 1
    sub t0, t0, t1
    la t2, tmp_12
    sw t0, 0(t2)
    la t0, tmp_12
    lw t0, 0(t0)
    li t1, 4
    bne t0, t1, branch_next_71
    la t2, block_19
    jr t2
branch_next_71:
    la t2, block_3
    jr t2
block_19:
    li t0, -7
    li t1, 2
    div t0, t0, t1
    la t2, tmp_13
    sw t0, 0(t2)
    la t0, tmp_13
    lw t0, 0(t0)
    li t1, -3
    bne t0, t1, branch_next_75
    la t2, block_20
    jr t2
branch_next_75:
    la t2, block_3
    jr t2
block_20:
    li t0, -2147483648
    la t2, var_10
    sw t0, 0(t2)
    li t0, 2147483647
    li t1, 1
    add t0, t0, t1
    la t2, tmp_14
    sw t0, 0(t2)
    la t0, tmp_14
    lw t0, 0(t0)
    la t1, var_10
    lw t1, 0(t1)
    bne t0, t1, branch_next_80
    la t2, block_21
    jr t2
branch_next_80:
    la t2, block_3
    jr t2
block_21:
    la t0, var_10
    lw t0, 0(t0)
    li t1, -1
    div t0, t0, t1
    la t2, tmp_15
    sw t0, 0(t2)
    la t0, tmp_15
    lw t0, 0(t0)
    la t1, var_10
    lw t1, 0(t1)
    bne t0, t1, branch_next_84
    la t2, block_22
    jr t2
branch_next_84:
    la t2, block_3
    jr t2
block_22:
    li t0, 5
    li t1, 0
    div t0, t0, t1
    la t2, tmp_16
    sw t0, 0(t2)
    la t0, tmp_16
    lw t0, 0(t0)
    li t1, -1
    bne t0, t1, branch_next_88
    la t2, block_23
    jr t2
branch_next_88:
    la t2, block_3
    jr t2
block_23:
    la a0, str_2
    li a7, 4
    ecall
    li a0, 10
    li a7, 11
    ecall
    la a0, var_3
    lw a0, 0(a0)
    li a7, 1
    ecall
    li a0, 10
    li a7, 11
    ecall
    la a0, str_3
    li a7, 4
    ecall
    li a0, 10
    li a7, 11
    ecall
    la a0, var_4
    lw a0, 0(a0)
    li a7, 1
    ecall
    li a0, 10
    li a7, 11
    ecall
    la a0, str_4
    li a7, 4
    ecall
    li a0, 10
    li a7, 11
    ecall
    la a0, var_8
    lw a0, 0(a0)
    li a7, 1
    ecall
    li a0, 10
    li a7, 11
    ecall
    la a0, str_5
    li a7, 4
    ecall
    li a0, 10
    li a7, 11
    ecall
    la t2, block_4
    jr t2
block_3:
    la a0, str_6
    li a7, 4
    ecall
    li a0, 10
    li a7, 11
    ecall
block_4:
    li a7, 10
    ecall
