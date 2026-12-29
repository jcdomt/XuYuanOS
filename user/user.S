.section .text
.global _user_start
_user_start:
    ldr x0, =user_message
    mov x1, #user_message_len
    mov x2, #0
    mov x8, #1            // write
    svc #0
    
    b pid_loop      // 是否陷入无限pid打印,测试进程切换

    bl print_pid


echo_loop:
    ldr x0, =user_buffer
    mov x1, #1
    mov x8, #0            // read
    svc #0
    ldr x0, =user_buffer
    mov x1, #1
    mov x8, #1            // write
    svc #0
    b echo_loop

pid_loop:
    bl print_pid
    // 打印完自己的pid后 尝试发起 YIELD 调用
    mov x8, #16
    // svc #0
    b pid_loop

print_pid:
    ldr x0, =pid_message
    mov x1, #pid_message_len
    mov x2, #0
    mov x8, #1
    svc #0              // PID

    ldr x0, =pid_buffer
    add w1, w16, #'0'
    strb w1, [x0]

    mov w1, #10             // '\n'
    strb w1, [x0, #1]

    mov x1, #2              // 一位数字 + 换行
    mov x8, #1              // XuYuanOS WRITE
    svc #0
    ret

user_message:
    .ascii "Hello from user mode!\n"
user_message_len = . - user_message

pid_message:
    .ascii "The Process ID is: "
pid_message_len = . - pid_message

.section .data
user_buffer:
    .skip 64
pid_buffer:
    .skip 20