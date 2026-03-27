;===============================================================================
; 流水灯控制程序 - AT89C51
; 作者: 张凡
; 日期: 2025-09-16
; 功能: 控制9个LED实现3种流水灯模式，通过3个按键控制
;===============================================================================

;===============================================================================
; 数据存储区定义 (使用内部RAM)
;===============================================================================
; 系统状态变量 - 使用内部RAM地址
SYSTEM_STATE    EQU  20H    ; 系统状态: 0=停止, 1=运行
CURRENT_MODE    EQU  21H    ; 当前模式: 0,1,2
FLOW_DIRECTION  EQU  22H    ; 流水方向: 0=右移, 1=左移 (仅模式0有效)
CURRENT_POS     EQU  23H    ; 当前LED位置 (模式0使用)
BLINK_STATE     EQU  24H    ; 闪烁状态 (模式1使用)
GATHER_STEP     EQU  25H    ; 汇集步数 (模式2使用)

; 按键处理变量
KEY_PREV_STATE1 EQU  26H    ; 按键1前一状态
KEY_PREV_STATE2 EQU  27H    ; 按键2前一状态  
KEY_PREV_STATE3 EQU  28H    ; 按键3前一状态
DELAY_COUNT1    EQU  29H    ; 延时计数器1
DELAY_COUNT2    EQU  2AH    ; 延时计数器2

;===============================================================================
; 程序代码段
;===============================================================================
        ORG     0000H       ; 程序起始地址
        LJMP    MAIN

;===============================================================================
; 主程序
;===============================================================================
MAIN:
        ; 初始化系统
        CALL    INIT_SYSTEM
        
MAIN_LOOP:
        ; 检测按键
        CALL    SCAN_KEYS
        
        ; 如果系统运行，执行对应模式的流水灯
        MOV     A, SYSTEM_STATE
        JZ      MAIN_LOOP   ; 系统停止，继续检测按键
        
        ; 根据当前模式执行相应的流水灯程序
        MOV     A, CURRENT_MODE
        JZ      MODE0_EXEC  ; 模式0
        CJNE    A, #1, CHECK_MODE2
        LJMP    MODE1_EXEC  ; 模式1
        
CHECK_MODE2:
        CJNE    A, #2, MAIN_LOOP
        LJMP    MODE2_EXEC  ; 模式2
        
MODE0_EXEC:
        CALL    MODE0_SINGLE_LED
        SJMP    DELAY_AND_LOOP
        
MODE1_EXEC:
        CALL    MODE1_ALL_BLINK
        SJMP    DELAY_AND_LOOP
        
MODE2_EXEC:
        CALL    MODE2_GATHER
        
DELAY_AND_LOOP:
        CALL    DELAY_500MS ; 延时500ms
        SJMP    MAIN_LOOP

;===============================================================================
; 系统初始化
;===============================================================================
INIT_SYSTEM:
        ; 清除所有LED
        CALL    CLEAR_ALL_LEDS
        
        ; 初始化系统状态
        MOV     SYSTEM_STATE, #0    ; 系统初始为停止状态
        MOV     CURRENT_MODE, #0    ; 初始模式0
        MOV     FLOW_DIRECTION, #0  ; 初始方向：右移
        MOV     CURRENT_POS, #0     ; 初始LED位置
        MOV     BLINK_STATE, #0     ; 初始闪烁状态
        MOV     GATHER_STEP, #0     ; 初始汇集步数
        
        ; 初始化按键状态（假设按键未按下时为高电平）
        MOV     KEY_PREV_STATE1, #0FFH
        MOV     KEY_PREV_STATE2, #0FFH
        MOV     KEY_PREV_STATE3, #0FFH
        
        RET

;===============================================================================
; 清除所有LED
;===============================================================================
CLEAR_ALL_LEDS:
        MOV     P0, #0FFH       ; P0口设为高电平（LED熄灭）
        CLR     P2.0    ; LED3
        CLR     P2.3    ; LED4
        CLR     P2.6    ; LED5
        CLR     P3.0    ; LED6
        CLR     P3.3    ; LED7
        CLR     P3.6    ; LED8
        RET

;===============================================================================
; 点亮指定位置的LED
; 输入: A = LED位置 (0-8)
;===============================================================================
LIGHT_LED:
        PUSH    ACC
        
        ; 先清除所有LED
        CALL    CLEAR_ALL_LEDS
        
        ; 根据位置点亮对应LED
        CJNE    A, #0, CHECK_LED1
        CLR     P0.0    ; LED0 (P0口用CLR点亮)
        SJMP    LED_EXIT
        
CHECK_LED1:
        CJNE    A, #1, CHECK_LED2
        CLR     P0.3    ; LED1 (P0口用CLR点亮)
        SJMP    LED_EXIT
        
CHECK_LED2:
        CJNE    A, #2, CHECK_LED3
        CLR     P0.6    ; LED2 (P0口用CLR点亮)
        SJMP    LED_EXIT
        
CHECK_LED3:
        CJNE    A, #3, CHECK_LED4
        SETB    P2.0    ; LED3
        SJMP    LED_EXIT
        
CHECK_LED4:
        CJNE    A, #4, CHECK_LED5
        SETB    P2.3    ; LED4
        SJMP    LED_EXIT
        
CHECK_LED5:
        CJNE    A, #5, CHECK_LED6
        SETB    P2.6    ; LED5
        SJMP    LED_EXIT
        
CHECK_LED6:
        CJNE    A, #6, CHECK_LED7
        SETB    P3.0    ; LED6
        SJMP    LED_EXIT
        
CHECK_LED7:
        CJNE    A, #7, CHECK_LED8
        SETB    P3.3    ; LED7
        SJMP    LED_EXIT
        
CHECK_LED8:
        SETB    P3.6    ; LED8

LED_EXIT:
        POP     ACC
        RET

;===============================================================================
; 按键扫描处理 (简化版本)
;===============================================================================
SCAN_KEYS:
        ; 检测P1.0按键 (启动/暂停)
        JB      P1.0, CHECK_KEY1_RELEASE
        ; 按键按下
        MOV     A, KEY_PREV_STATE1
        JZ      CHECK_KEY_DIR   ; 上次已经按下，跳过
        ; 按键第一次按下，切换系统状态
        MOV     A, SYSTEM_STATE
        XRL     A, #01H         ; 切换bit0
        MOV     SYSTEM_STATE, A
        MOV     KEY_PREV_STATE1, #0
        SJMP    CHECK_KEY_DIR

CHECK_KEY1_RELEASE:
        ; 按键释放
        MOV     KEY_PREV_STATE1, #1

CHECK_KEY_DIR:
        ; 检测P1.2按键 (方向切换) - 仅在模式0有效
        MOV     A, CURRENT_MODE
        JNZ     CHECK_KEY_MODE  ; 不是模式0，跳过方向检测
        
        JB      P1.2, CHECK_KEY2_RELEASE
        ; 按键按下
        MOV     A, KEY_PREV_STATE2
        JZ      CHECK_KEY_MODE   ; 上次已经按下，跳过
        ; 按键第一次按下，切换方向
        MOV     A, FLOW_DIRECTION
        XRL     A, #01H         ; 切换bit0
        MOV     FLOW_DIRECTION, A
        MOV     KEY_PREV_STATE2, #0
        SJMP    CHECK_KEY_MODE

CHECK_KEY2_RELEASE:
        ; 按键释放
        MOV     KEY_PREV_STATE2, #1

CHECK_KEY_MODE:
        ; 检测P1.4按键 (模式切换)
        JB      P1.4, CHECK_KEY3_RELEASE
        ; 按键按下
        MOV     A, KEY_PREV_STATE3
        JZ      SCAN_KEYS_EXIT   ; 上次已经按下，跳过
        ; 按键第一次按下，切换模式
        MOV     A, CURRENT_MODE
        INC     A
        CJNE    A, #3, MODE_NO_OVERFLOW
        MOV     A, #0              ; 溢出回到模式0
MODE_NO_OVERFLOW:
        MOV     CURRENT_MODE, A
        ; 重置相关状态
        MOV     CURRENT_POS, #0
        MOV     BLINK_STATE, #0
        MOV     GATHER_STEP, #0
        MOV     KEY_PREV_STATE3, #0
        SJMP    SCAN_KEYS_EXIT

CHECK_KEY3_RELEASE:
        ; 按键释放
        MOV     KEY_PREV_STATE3, #1

SCAN_KEYS_EXIT:
        RET

;===============================================================================
; 模式0: 单个LED流水
;===============================================================================
MODE0_SINGLE_LED:
        MOV     A, CURRENT_POS
        CALL    LIGHT_LED
        
        ; 根据方向更新位置
        MOV     A, FLOW_DIRECTION
        JZ      FLOW_RIGHT      ; 0=右移
        
        ; 左移
        MOV     A, CURRENT_POS
        JZ      REVERSE_TO_RIGHT ; 到达左边界，反向
        DEC     A
        MOV     CURRENT_POS, A
        RET

REVERSE_TO_RIGHT:
        MOV     FLOW_DIRECTION, #0
        MOV     A, #1
        MOV     CURRENT_POS, A
        RET

FLOW_RIGHT:
        ; 右移
        MOV     A, CURRENT_POS
        CJNE    A, #8, CONTINUE_RIGHT
        ; 到达右边界，反向
        MOV     FLOW_DIRECTION, #1
        MOV     A, #7
        MOV     CURRENT_POS, A
        RET

CONTINUE_RIGHT:
        INC     A
        MOV     CURRENT_POS, A
        RET

;===============================================================================
; 模式1: 全部LED同步闪烁
;===============================================================================
MODE1_ALL_BLINK:
        MOV     A, BLINK_STATE
        JZ      TURN_ON_ALL
        
        ; 关闭所有LED
        CALL    CLEAR_ALL_LEDS
        MOV     BLINK_STATE, #0
        RET

TURN_ON_ALL:
        ; 点亮所有LED
        CLR     P0.0    ; LED0 (P0口用CLR点亮)
        CLR     P0.3    ; LED1 (P0口用CLR点亮)
        CLR     P0.6    ; LED2 (P0口用CLR点亮)
        SETB    P2.0    ; LED3
        SETB    P2.3    ; LED4
        SETB    P2.6    ; LED5
        SETB    P3.0    ; LED6
        SETB    P3.3    ; LED7
        SETB    P3.6    ; LED8
        MOV     BLINK_STATE, #1
        RET

;===============================================================================
; 模式2: 两端LED向中间汇集
;===============================================================================
MODE2_GATHER:
        MOV     A, GATHER_STEP
        
        ; 清除所有LED
        CALL    CLEAR_ALL_LEDS
        
        ; 根据汇集步数点亮对应LED
        CJNE    A, #0, CHECK_STEP1
        CLR     P0.0    ; LED0 (P0口用CLR点亮)
        SETB    P3.6    ; LED8
        SJMP    UPDATE_GATHER_STEP

CHECK_STEP1:
        CJNE    A, #1, CHECK_STEP2
        CLR     P0.3    ; LED1 (P0口用CLR点亮)
        SETB    P3.3    ; LED7
        SJMP    UPDATE_GATHER_STEP

CHECK_STEP2:
        CJNE    A, #2, CHECK_STEP3
        CLR     P0.6    ; LED2 (P0口用CLR点亮)
        SETB    P3.0    ; LED6
        SJMP    UPDATE_GATHER_STEP

CHECK_STEP3:
        CJNE    A, #3, CHECK_STEP4
        SETB    P2.0    ; LED3
        SETB    P2.6    ; LED5
        SJMP    UPDATE_GATHER_STEP

CHECK_STEP4:
        ; 最后一步，点亮中间LED
        SETB    P2.3    ; LED4

UPDATE_GATHER_STEP:
        MOV     A, GATHER_STEP
        INC     A
        CJNE    A, #5, NO_GATHER_RESET
        MOV     A, #0           ; 重置汇集步数
NO_GATHER_RESET:
        MOV     GATHER_STEP, A
        RET

;===============================================================================
; 延时函数 - 约1.5秒（增加延时）
;===============================================================================
DELAY_500MS:
        MOV     R5, #15         ; 最外层循环15次
DELAY_OUTER_LOOP:
        MOV     R6, #10         ; 外层循环10次
DELAY_100MS_LOOP:
        MOV     R7, #200        ; 内层循环200次
DELAY_500US_LOOP:
        NOP
        NOP
        NOP
        NOP
        NOP
        NOP
        NOP
        NOP
        DJNZ    R7, DELAY_500US_LOOP
        DJNZ    R6, DELAY_100MS_LOOP
        DJNZ    R5, DELAY_OUTER_LOOP
        RET

        END
