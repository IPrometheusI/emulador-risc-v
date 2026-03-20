.eqv TOTAL_PIXELS, 8192 # The total ammount of pixels in the screen
.eqv FOUR_BYTES, 4 # The displacement in memory is done words which equals four bytes

.eqv TITLE_SCREEN_FIRST_LINE_ROW_Y, 1
.eqv TITLE_SCREEN_SECOND_LINE_ROW_Y, 12

.eqv PONG_TEXT_X, 5
.eqv PONG_TEXT_Y, 5
.eqv PONG_TEXT_H, 5

.eqv PRESS_TEXT_X, 12
.eqv PRESS_TEXT_Y, 16
.eqv PRESS_TEXT_H, 4

.eqv NAME_TEXT_X 1
.eqv NAME_TEXT_Y 24
.eqv NAME_TEXT_H, 4

.eqv KEY_INPUT_ADDRESS 0xFFFF0004
.eqv KEY_STATUS_ADDRESS 0xFFFF0000


# Constantes para la rutina
.eqv UnitWidth 8
.eqv UnitHeight, 8
.eqv DisplayWidth, 512
.eqv DisplayHeight, 256
.eqv BlockSize, 10      # Anchura del permetro en bloques

# For reference of those addreses check https://www.it.uu.se/education/course/homepage/os/vt18/module-1/memory-mapped-io/
.eqv ASCII_1 0x00000031
.eqv ASCII_2 0x00000032

.eqv MOV_UP 1
.eqv MOV_DOWN 2
.eqv MOV_STAY 0
.eqv MOV_RIGHT 4
.eqv MOV_LEFT 3
.eqv draw_bomb 5
.eqv draw_bomb_2 6

.eqv INITIAL_PADDLE_POSITION 13

.eqv INITIAL_BALL_X_POS 32
.eqv INITIAL_BALL_Y_POS 0

.eqv SCORE_FIRST_ROW_POINTS 5
.eqv SCORE_SECOND_ROW_POINTS 6
.eqv ROW_1 1
.eqv ROW_3 3
.eqv P1_SCORE_COLUMN 1
.eqv P2_SCORE_COLUMN 54
.eqv GAME_WIN_POINTS 10

.eqv PADDLE_LENGTH 0

.eqv TOP_PADDLE_Y_ROW 0
.eqv BOTTOM_PADDLE_Y_ROW 31 #  31 - 5 = 26 Thats the lowest point that paddle y can reach
.eqv LEFT_PADDLE_X_COL 0
.eqv RIGHT_PADDLE_X_COL 63



.eqv PLAYER_1_PADDLE_X_POS 2
.eqv PLAYER_2_PADDLE_X_POS 255

.eqv FIRST_COLUMN 0
.eqv LAST_COLUMN 63

.eqv BALL_RIGHT_DIR 1
.eqv BALL_LEFT_DIR -1
.eqv BALL_UP_DIR -1
.eqv BALL_DOWN_DIR 1

.eqv BALL_Y_VELOCITY_REDUCTION -1

.eqv LEFT_COLLISION_X_POS 14
.eqv RIGHT_COLLISION_X_POS 49

# The constants for the ball-pallet collision position
.eqv TOP_HIGH 0
.eqv TOP_MID 1
.eqv TOP_LOW 2
.eqv BOTTOM_HIGH 3
.eqv BOTTOM_MID 4
.eqv BOTTOM_LOW 5

# The horizontal wall limits
.eqv Y_DOWN_LIMIT 31
.eqv Y_UP_LIMIT 0

.eqv Y_MAX_COLLISION_VELOCITY 1

# Player modes
.eqv ONE_PLAYER_MODE 1
.eqv TWO_PLAYER_MODE 2


# ASSCII characters

.eqv ASCII_W 119
.eqv ASCII_A 97
.eqv ASCII_S 115
.eqv ASCII_D 100
.eqv ASCII_T 116 # lanzo bomba
.eqv ASCII_Y 121 # lanzo segunda bomba


.eqv ASCII_O 111
.eqv ASCII_L 108



# The coordinates of the end game screen

.eqv P_CHAR_WIN_X 26
.eqv P_CHAR_WIN_Y 5
.eqv P_CHAR_WIN_H 5

.eqv PLAYER_NUM_WIN_X 33
.eqv PLAYER_NUM_WIN_Y 5
.eqv PLAYER_NUM_WIN_H 5

.eqv WINS_TEXT_X, 21
.eqv WINS_TEXT_Y, 16
.eqv WINS_TEXT_H, 5


 # Begin of the data section
.data
	color_white:	.word 0x00ffffff
	color_black:	.word 0x00000000
	color_red:	.word 0x00ff0000
	color_cyan: 	.word 0x0000ffff
	color_orange:	.word 0x00ffa500
	color_gray:	.word 0x00808080
	color_rosa:     .word 0xFF4080
	color_piel:	.word 0x00F5E49C
	#color_dest:	.word 0x008D5524
	#color_dest:	.word 0x00FFFC4E
	color_dest:	.word 0x0087CEEB
	color_blue:	.word 0x002596BE
	color_yellow:	.word 0x00FFFC4E
	color_purple:	.word 0x00B74EFF
	color_dark_blue:.word 0x0015127D
	
	base_enemy_color: .word 0x006F3198
	#Morado
	color_enemy_1:  .word 0x006F3198
	#Verde
	color_enemy_2:	.word 0x0022B14C
	#Naranja
	color_enemy_3:	.word 0x00FF7E00
	
	color_powerup_speed:	.word 0x00F32C2C
	color_powerup_add:	.word 0x00F42424
	color_powerup_range:	.word 0x00F71A1A
	
	player_mode:	.word 0
		
	ball_x_dir:	.word BALL_RIGHT_DIR	    # The ball starts going right
	ball_y_speed:	.word -1	# The wait steps before moving in the y axis
	ball_y_dir:	.word -1	# The ball starts going down
	p1_score:	.word 0			
	p2_score: 	.word 0			
	computer_count:	.word 0			
	contador: 	.word 0	
	contador_2: 	.word 0	
	count:	 	.word 0		
	computer_speed:	.word 0		#Used after first collision
	level:		.word 6		
	
	player_x:	.word 3   #
	player_y:	.word 6   #
	
	#Posiciones de aparicion del enemigo 1
	enemy_1_1_x:  .word 54   
	enemy_1_1_y:  .word 6   
	
	enemy_1_2_x:  .word 9   
	enemy_1_2_y:  .word 17   
	
	enemy_1_3_x:  .word 25   
	enemy_1_3_y:  .word 29  
	
	
	msg_x:   .asciz  "x="
	msg_y:   .asciz "y="
	newline: .asciz "\n"
	separator: .asciz "###########################\n"
	gp_value_up: .asciz "gp_up="
	gp_value_down: .asciz "gp_down="
	gp_value_left: .asciz "gp_left="
	gp_value_right: .asciz "gp_right="
	mapeo_xy: .asciz "conversion xy: "
	
	bomb_pos_x: .word 0
	bomb_pos_y: .word 0
	bomb_active: .word 0
	bomb_erase: .word 0
	
	bomb_pos_x_2: .word 0
	bomb_pos_y_2: .word 0
	bomb_active_2: .word 0
	bomb_erase_2: .word 0
	
	life1_x: .word 1
	life1_y: .word 1
	life2_x: .word 3
	life2_y: .word 1
	life3_x: .word 5
	life3_y: .word 1
	
	contador_vidas: .word 3
	contador_enemigos: .word 3
	
	enemy_movement: .word 0

	nivel_1: .word 0
	nivel_2: .word 1
	nivel_3: .word 2
	
	corrimiento_niveles: .word 0
	
	timer_position_x: .word 35
	timer_position_y: .word 1
	
	timer_movement: .word 0
	
	timer_invulnerability: .word 0
	
	#Powerups taken
	take_bomb:	.word 0
	take_speed:	.word 0
	take_range:	.word 0
.text

	
    	new_game:
	li a0, 3
	sw a0, contador_vidas, t2
	
	
	jal clear_board
	jal draw_title_screen
	jal intro_sound
	
	select_1_or_2_players:
    	lw t0, KEY_INPUT_ADDRESS # Verify if the player pressed an input
    	li t1, ASCII_1
    	beq t0, t1, one_player_mode
    	li t1, ASCII_2
    	
    	li a0, 250
    	li a7, 32
    	ecall
    	
    	j select_1_or_2_players # If a key was not pressed go back to the loop
    	
    one_player_mode:
    	li t0, 1
    	sw t0, player_mode, t1
    	j start_game
    
    #two_player_mode:
    	li t0, 2
    	sw t0, player_mode, t1
    	j start_game
    	
    start_game:
    	sw zero, KEY_STATUS_ADDRESS, t0 # This clears the status if a key was pressed
    
    j new_round
    

    	
    play:
    	li t0, 1
    	sw t0, player_mode, t1
    
 
    	sw zero, KEY_STATUS_ADDRESS, t0 # This clears the status if a key was pressed
    
    j new_game	

# pantalla de win
     win:
	
	jal white_board
	jal draw_win
	jal sw_sound
	
	select1:
    	lw t0, KEY_INPUT_ADDRESS # Verify if the player pressed an input
    	li t1, ASCII_2
    	beq t0, t1, play1
    	   	
    	li a0, 250
    	li a7, 32
    	ecall
    	
    	j select1 # If a key was not pressed go back to the loop
    	
    play1:
    	li t0, 1
    	sw t0, player_mode, t1
    
 
    	sw zero, KEY_STATUS_ADDRESS, t0 # This clears the status if a key was pressed
    
    j new_game
# Function: new_round
#	The function does not have parameters, but due to speed internally uses the following convention
#		s0 stores the p1 dir
#		s1 stores the p2 dir
#		s2 stores thel ball x velocity
#		s3 stores the ball y velocity
#		s4 stores the player 1 paddle position X
#		s5 stores the player 2 paddle position Y
#		s6 stores the ball x position
# 		s7 stores tghe ball y position
# This function is part of the main loop, so it does not require to save the state of the s registers
# but if it were an internal function, it should save each state.
new_round:
	li t0, 35
	sw t0, timer_position_x, t2
	sw zero, corrimiento_niveles, t2
	sw zero, timer_invulnerability, t2
	#Initialize of the required register state for  the new round
	li t0, 1
	sw t0, ball_y_speed, t1
	li t0, -1
	sw t0, ball_y_dir, t1
	sw zero, computer_speed, t1
	sw zero, computer_count, t1
	
	sw zero, bomb_active, t1
	sw zero, bomb_active_2, t1
	
	li a0, 54
	li a1, 6
	sw a0, enemy_1_1_x, t6
	sw a1, enemy_1_1_y, t5
	
	li a0, 9
	li a1, 17
	sw a0, enemy_1_2_x, t6
	sw a1, enemy_1_2_y, t5
	
	li a0, 25
	li a1, 29
	sw a0, enemy_1_3_x, t6
	sw a1, enemy_1_3_y, t5
	
	li a0, 0
	sw a0, take_bomb, t5
	sw a0, take_speed, t5
	sw a0, take_range, t5
	
	lw a0, base_enemy_color
	sw a0, color_enemy_1, t5
	
	li a0, 0
	sw a0, corrimiento_niveles, t2
	
	li a0, 3
	sw a0, contador_vidas, t2
	sw a0, contador_enemigos, t2
	
	
	
	

	
	li s0, MOV_STAY
	li s1, MOV_STAY
	lw s2, ball_x_dir
	lw s3, ball_y_speed
	li s4, INITIAL_PADDLE_POSITION
	li s5, INITIAL_PADDLE_POSITION
	li s6, INITIAL_BALL_X_POS
	li s7, INITIAL_BALL_Y_POS
	
	jal clear_board
	jal draw_map_elements
	jal barreras_laterales
	jal draw_life
	
	lw a0, player_x
	lw a1, player_y
	lw a2, color_red
	li a3, MOV_STAY
	jal draw_paddle
		
	jal draw_dest	
	
	li a0, 1000
	li a7, 32		
	ecall		# 1 second delay

	j main_game_loop
	
level_2:
	li t0, 35
	sw t0, timer_position_x, t2
	li t0, 1
	sw t0, corrimiento_niveles, t2
	li t0, 3
	sw t0, contador_enemigos, t2
	
	sw zero, bomb_active, t2
	sw zero, bomb_active_2, t2
	
	sw zero, timer_invulnerability, t2
	#Initialize of the required register state for  the new round	
	li s0, MOV_STAY
	li s1, MOV_STAY
	li s4, INITIAL_PADDLE_POSITION
	li s5, INITIAL_PADDLE_POSITION
	li s6, INITIAL_BALL_X_POS
	li s7, INITIAL_BALL_Y_POS
	
	jal clear_board
	jal draw_map_elements
	jal barreras_laterales
	jal draw_life
	jal draw_dest
	
	li a0, 3
	sw a0, contador_vidas, t2
	
    	lw a2, color_cyan
    	# Coordenadas (29,2); (31,2); (33,2)
    	li a0, 29
    	li a1, 2
    	jal draw_point
	
	li a0, 31
    	jal draw_point
    	
    	li a0, 33
    	jal draw_point
	
	li t0, 54
	li t1, 6
	lw a2, color_enemy_2
	sw a2, color_enemy_1, t2	
	sw t0, enemy_1_1_x, t2
	sw t1, enemy_1_1_y, t2
	
	li t0, 9
	li t1, 17
	lw a2, color_enemy_2
	sw a2, color_enemy_1, t2
	sw t0, enemy_1_2_x, t2
	sw t1, enemy_1_2_y, t2
	
	li t0, 25
	li t1, 29
	lw a2, color_enemy_2
	sw a2, color_enemy_1, t2
	sw t0, enemy_1_3_x, t2
	sw t1, enemy_1_3_y, t2
	
	li a0, 3
	li a1, 6
	sw a0, player_x,t2
	sw a1, player_y,t2
	
	lw a0, player_x
	lw a1, player_y
	lw a2, color_red
	li a3, MOV_STAY
	jal draw_paddle

	li a0, 1000
	li a7, 32		
	ecall		# 1 second delay

	j main_game_loop	
		
level_3:
	li t0, 35
	sw t0, timer_position_x, t2
	li t0, 2
	sw t0, corrimiento_niveles, t2
	li a0, 3
	sw a0, contador_vidas, t2
	
	li t0, 3
	sw t0, contador_enemigos, t2
	
	sw zero, bomb_active, t2
	sw zero, bomb_active_2, t2
	
	sw zero, timer_invulnerability, t2
	#Initialize of the required register state for  the new round	
	li s0, MOV_STAY
	li s1, MOV_STAY
	li s4, INITIAL_PADDLE_POSITION
	li s5, INITIAL_PADDLE_POSITION
	li s6, INITIAL_BALL_X_POS
	li s7, INITIAL_BALL_Y_POS
	
	jal clear_board
	jal draw_map_elements
	jal barreras_laterales
	jal draw_life
	jal draw_dest
	
    	lw a2, color_cyan
    	# Coordenadas (29,2); (31,2); (33,2)
    	li a0, 29
    	li a1, 2
    	jal draw_point
    	
    	li a0, 31
    	jal draw_point
    	
    	li a0, 33
    	jal draw_point
    	
	# Coordenadas (29,1); (31,1); (33,1)
	lw a2, color_yellow
	li a1, 1
	li a0, 29
	jal draw_point
	
	li a0, 31
	jal draw_point
	
	li a0, 33
	jal draw_point
    	
    	
	
	
	li t0, 54
	li t1, 6
	lw a2, color_enemy_3
	sw a2, color_enemy_1, t2	
	sw t0, enemy_1_1_x, t2
	sw t1, enemy_1_1_y, t2
	
	li t0, 9
	li t1, 17
	lw a2, color_enemy_3
	sw a2, color_enemy_1, t2
	sw t0, enemy_1_2_x, t2
	sw t1, enemy_1_2_y, t2
	
	li t0, 25
	li t1, 29
	lw a2, color_enemy_3
	sw a2, color_enemy_1, t2
	sw t0, enemy_1_3_x, t2
	sw t1, enemy_1_3_y, t2
	
	li a0, 3
	li a1, 6
	sw a0, player_x,t2
	sw a1, player_y,t2
	
	lw a0, player_x
	lw a1, player_y
	lw a2, color_red
	li a3, MOV_STAY
	jal draw_paddle

	li a0, 1000
	li a7, 32		
	ecall		# 1 second delay

	j main_game_loop
	

		
draw_dest:
    addi sp, sp, -4      # Reserva espacio para guardar ra
    sw ra, 0(sp)         # Guarda ra en el stack

    # Usa color_dest en lugar de color_white
    lw a2, color_dest
    
    # Primer grupo de coordenadas
    li a0, 14
    li a1, 6
    jal draw_box

    li a0, 18
    li a1, 6
    jal draw_box

    li a0, 24
    li a1, 4
    jal draw_box

    li a0, 30
    li a1, 6
    jal draw_box

    li a0, 44
    li a1, 4
    jal draw_box

    li a0, 50
    li a1, 6
    jal draw_box

    # Segundo grupo de coordenadas
    li a0, 6
    li a1, 10
    jal draw_box

    li a0, 14
    li a1, 10
    jal draw_box

    li a0, 34
    li a1, 10
    jal draw_box

    li a0, 38
    li a1, 10
    jal draw_box

    # Tercer grupo de coordenadas
    li a0, 10
    li a1, 14
    jal draw_box

    li a0, 46
    li a1, 14
    jal draw_box

    li a0, 54
    li a1, 14
    jal draw_box

    # Cuarto grupo de coordenadas
    li a0, 10
    li a1, 18
    jal draw_box

    li a0, 18
    li a1, 18
    jal draw_box

    li a0, 22
    li a1, 18
    jal draw_box

    li a0, 30
    li a1, 18
    jal draw_box

    li a0, 38
    li a1, 18
    jal draw_box

    li a0, 50
    li a1, 18
    jal draw_box

    # Quinto grupo de coordenadas
    li a0, 14
    li a1, 22
    jal draw_box

    li a0, 34
    li a1, 22
    jal draw_box

    # Sexto grupo de coordenadas

    li a0, 6
    li a1, 26
    jal draw_box

    li a0, 22
    li a1, 26
    jal draw_box

    li a0, 34
    li a1, 26
    jal draw_box

    li a0, 46
    li a1, 26
    jal draw_box

    li a0, 54
    li a1, 26
    jal draw_box
    
    #Coordenadas de los powerups
    li a0, 30
    li a1, 24
    jal draw_box
    
    li a0, 42
    jal draw_box
    
    li a0, 50
    jal draw_box


    # Fin de los puntos adicionales

    lw ra, 0(sp)         # Restaura ra del stack
    addi sp, sp, 4       # Libera el espacio reservado en el stack
    jr ra       	
	
barreras_laterales:
	
	addi sp, sp, -4
	sw ra, 0(sp)
	
#-------------------Barreras laterales-------------------		

	li a0, 0     #posicion en x
	li a1, 4    #donde termina la barra en y
	lw a2, color_white #color del pixel
	li a3, 31    #donde empieza a dibuar la barra en y
	jal draw_vertical_line
	
	li a0, 1    #posicion en x
	li a1, 4    #donde termina la barra en y
	lw a2, color_white #color del pixel
	li a3, 31    #donde empieza a dibuar la barra en y
	jal draw_vertical_line
	
	
	li a0, 63     #posicion en x
	li a1, 4    #donde termina la barra en y
	lw a2, color_white #color del pixel
	li a3, 31    #donde empieza a dibuar la barra en y
	jal draw_vertical_line

	
	li a0, 62     #posicion en x
	li a1, 4    #donde termina la barra en y
	lw a2, color_white #color del pixel
	li a3, 31    #donde empieza a dibuar la barra en y
	jal draw_vertical_line
	
	
	li a0, 61     #posicion en x
	li a1, 4    #donde termina la barra en y
	lw a2, color_white #color del pixel
	li a3, 31    #donde empieza a dibuar la barra en y
	jal draw_vertical_line
	
	li a0, 60     #posicion en x
	li a1, 4    #donde termina la barra en y
	lw a2, color_white #color del pixel
	li a3, 31    #donde empieza a dibuar la barra en y
	jal draw_vertical_line
	
	
#-------------------Barreras superiores-------------------	
	

	
	li a0, 0 #inicio posicion en x
	li a1, 3 #posicion en y
	lw a2, color_white
	li a3, 63 #fin posicion en x
	jal draw_horizontal_line
		
	li a0, 0 #inicio posicion en x
	li a1, 31 #posicion en y
	lw a2, color_white
	li a3, 62 #fin posicion en x
	jal draw_horizontal_line
	
		
	li a0, 0 #inicio posicion en x
	li a1, 30 #posicion en y
	lw a2, color_white
	li a3, 62 #fin posicion en x
	jal draw_horizontal_line
	
	lw ra, 0(sp)
	addi sp, sp, 4
	
	jr ra	
	
	# #Function: kill_enemy_counter
#Parameters:
#	t3: contador enemigos  						

	kill_enemy_counter:
	addi sp,sp,-4
	sw ra, 0(sp)
	
	lw t3, contador_enemigos
	addi t3, t3, -1
			
	bne t3, x0, .no_haga
	jal draw_portal
	.back:
	.no_haga:
	
	sw t3, contador_enemigos, t2
	lw ra, 0(sp)
	addi sp, sp,4
	jr ra
	
	
    game_over:
	
	jal clear_board
	jal draw_game_over
	jal game_over_sound
	
	select:
    	lw t0, KEY_INPUT_ADDRESS # Verify if the player pressed an input
    	li t1, ASCII_2
    	beq t0, t1, play
    	   	
    	li a0, 250
    	li a7, 32
    	ecall
    	
    	j select # If a key was not pressed go back to the loop
# #Function: draw_life and erase_life
#Parameters:
#	a0: life x coordinate  						
#       a1: life y coordinate	
		
erase_life:
	addi sp,sp,-4
	sw ra, 0(sp)	
	lw a2, color_black
		
	lw t3, contador_vidas
	addi t3, t3, -1
	
	li a5, 2
	li a6, 1
	li a7,0
		
	bne a5, t3, .life_2
	
	li a0, 5
	li a1, 1
	jal draw_point

	.life_2:


	bne a6, t3, .life_1
	
	li a0, 3
	li a1, 1	
	jal draw_point
	
	.life_1:


	bne a7, t3, .nada
	
	li a0, 1
	li a1, 1		
	jal draw_point
		
	.nada:
	bne t3, x0, .dale
	jal game_over
	.dale:
	
	sw t3, contador_vidas, t2
	lw ra, 0(sp)
	addi sp, sp,4
	jr ra
	   
    #Codigo pintar vidas
draw_life:
	addi sp,sp,-4
	sw ra, 0(sp)	
	lw a2, color_rosa	
	
	li a0, 1
	li a1, 1		
	jal draw_point
	
	li a0, 3
	li a1, 1	
	jal draw_point
	
	li a0, 5
	li a1, 1
	jal draw_point
	
	lw ra, 0(sp)
	addi sp, sp,4
	jr ra	
	
undraw_add_bomb:

	addi sp, sp, -4
	sw ra, 0(sp)
	
	li t1, 1
	sw t1, take_bomb, t6
	
	li a0, 29
	li a1, 24
	li a3, 25
	lw a2, color_black
	jal draw_vertical_line
	
	li a0, 32
	jal draw_vertical_line
	
	li a0, 30
	li a3, 31
	li a1, 23
	jal draw_horizontal_line
	
	li a1, 26
	jal draw_horizontal_line
	
	li a0, 30
	li a1, 24
	jal draw_point
	
	li a0, 31
	jal draw_point
	
	li a1, 25
	jal draw_point
	
	li a0, 30
	jal draw_point
	
	lw ra, 0(sp)
	addi sp, sp, 4
	jr ra	

draw_add_bomb:

	addi sp, sp, -4
	sw ra, 0(sp)
	
	lw t1, take_bomb
	
	bne t1, zero, .end_bomb
	
	li a0, 29
	li a1, 24
	li a3, 25
	lw a2, color_powerup_add
	jal draw_vertical_line
	
	li a0, 32
	jal draw_vertical_line
	
	li a0, 30
	li a3, 31
	li a1, 23
	jal draw_horizontal_line
	
	li a1, 26
	jal draw_horizontal_line
	
	li a0, 30
	li a1, 24
	lw a2, color_yellow
	jal draw_point
	
	li a0, 31
	lw a2, color_cyan
	jal draw_point
	
	li a1, 25
	lw a2, color_black
	jal draw_point
	
	li a0, 30
	lw a2, color_cyan
	jal draw_point

		lw ra, 0(sp)
		addi sp, sp, 4
		jr ra
	
	.end_bomb:
		lw ra, 0(sp)
		addi sp, sp, 4
		jr ra
	
undraw_speed:

	addi sp, sp, -4
	sw ra, 0(sp)
	
	li t1, 1
	sw t1, take_speed, t6
	
	li a0, 41
	li a1, 24
	li a3, 25
	lw a2, color_black
	jal draw_vertical_line
	
	li a0, 44
	jal draw_vertical_line
	
	li a0, 42
	li a3, 43
	li a1, 23
	jal draw_horizontal_line
	
	li a1, 26
	jal draw_horizontal_line
	
	li a0, 42
	li a1, 24
	li a3, 25
	jal draw_vertical_line
	
	li a0, 43
	li a1, 24
	jal draw_point
	
	li a0, 43
	li a1, 25
	jal draw_point
	

		
	lw ra, 0(sp)
	addi sp, sp, 4
	jr ra	
	
		
draw_speed:

	addi sp, sp, -4
	sw ra, 0(sp)
	
	lw t1, take_speed
	
	bne t1, zero, .end_speed
	
	li a0, 41
	li a1, 24
	li a3, 25
	lw a2, color_powerup_speed
	jal draw_vertical_line
	
	li a0, 44
	jal draw_vertical_line
	
	li a0, 42
	li a3, 43
	li a1, 23
	jal draw_horizontal_line
	
	li a1, 26
	jal draw_horizontal_line
	
	li a0, 42
	li a1, 24
	li a3, 25
	lw a2, color_gray
	jal draw_vertical_line
	
	li a0, 43
	li a1, 24
	lw a2, color_black
	jal draw_point
	
	li a0, 43
	li a1, 25
	lw a2, color_gray
	jal draw_point
	
		lw ra, 0(sp)
		addi sp, sp, 4
		jr ra
	
	.end_speed:
		lw ra, 0(sp)
		addi sp, sp, 4
		jr ra	
	
undraw_range:

	addi sp, sp, -4
	sw ra, 0(sp)
	
	li t1, 1
	sw t1, take_range, t6
	
	li a0, 49
	li a1, 24
	li a3, 25
	lw a2, color_black
	jal draw_vertical_line
	
	li a0, 52
	jal draw_vertical_line
	
	li a0, 50
	li a3, 51
	li a1, 23
	jal draw_horizontal_line
	
	li a1, 26
	jal draw_horizontal_line
	
	li a0, 50
	li a1, 24
	jal draw_point
	
	li a0, 51
	li a1, 24
	lw a2, color_black
	jal draw_point
	
	li a0, 51
	li a1, 25
	jal draw_point
	
	li a0, 50
	li a1, 25
	jal draw_point
	
	
	lw ra, 0(sp)
	addi sp, sp, 4
	jr ra


draw_range:

	addi sp, sp, -4
	sw ra, 0(sp)
	
	lw t1, take_range
	
	bne t1, zero, .end_range
	
	li a0, 49
	li a1, 24
	li a3, 25
	lw a2, color_powerup_range
	jal draw_vertical_line
	
	li a0, 52
	jal draw_vertical_line
	
	li a0, 50
	li a3, 51
	li a1, 23
	jal draw_horizontal_line
	
	li a1, 26
	jal draw_horizontal_line
	
	li a0, 50
	li a1, 24
	lw a2, color_orange
	jal draw_point
	
	li a0, 51
	li a1, 24
	lw a2, color_black
	jal draw_point
	
	li a0, 51
	li a1, 25
	lw a2, color_orange
	jal draw_point
	
	li a0, 50
	li a1, 25
	lw a2, color_black
	jal draw_point
	
		lw ra, 0(sp)
		addi sp, sp, 4
		jr ra
	
	.end_range:
		lw ra, 0(sp)
		addi sp, sp, 4
		jr ra
	
kill_count_enemy:
    addi sp, sp, -4
    sw ra, 0(sp)

    lw a2, color_cyan
    # Coordenadas (29,2); (31,2); (33,2)
    li s1, 2
    li s0, 29
    jal check_and_draw
    li s0, 31
    jal check_and_draw
    li s0, 33
    jal check_and_draw

    # Coordenadas (29,1); (31,1); (33,1)
    lw a2, color_yellow
    li s1, 1
    li s0, 29
    jal check_and_draw
    li s0, 31
    jal check_and_draw
    li s0, 33
    jal check_and_draw

    # Coordenadas (29,0); (31,0); (33,0)
    lw a2, color_rosa
    li s1, 0
    li s0, 29
    jal check_and_draw
    li s0, 31
    jal check_and_draw
    li s0, 33
    jal check_and_draw
    
	check_and_draw:
	    slli t4, s0, 2   # pos x la multiplico por 4
	    slli t5, s1, 8   # pos y la multiplico por 256
	    add t6, t4, t5   # Suma para obtener posicion gp
	    add t6, gp, t6
	    lw t3, 0(t6)
	    beq t3, zero, .prepare_draw_point
	    jr ra

	    .prepare_draw_point:
   		mv a0, s0
    		mv a1, s1
   		jal draw_point
   		jal play_point_sound
    lw ra, 0(sp)
    addi sp, sp, 4
    jr ra
  
  #sonido
    play_point_sound:
	# Plays a sound when a player scores
	addi sp, sp, -4
	sw ra, 0(sp)
	li a0, 80
	li a1, 300
	li a2, 121
	li a3, 127
	li a7, 31
	ecall
	
	li a0, 80
	li a1, 300
	li a2, 121
	li a3, 127
	li a7, 31
	ecall
	
	li a0, 80
	li a1, 300
	li a2, 121
	li a3, 127
	li a7, 31
	ecall

	li a0, 80
	li a1, 300
	li a2, 121
	li a3, 127
	li a7, 31
	ecall
	
	lw ra, 0(sp)
	addi sp, sp, 4
	jr ra
			

#Function: check_color_collision
#Parameters:
#	s0: player x coordinate  						
#       s1: player y coordinate	

check_color_collision:
		
    #----------------Chequea el bloque x+1--------------------
    slli t4, s0, 2 	#pos x la multiplico por 4          
    slli t5, s1, 8 	#pos y la multiplico por 256         
    add t6, t4, t5 	#Suma para obtener posicion gp
	
    addi t6,t6,4 	#A la suma, se le suma 4 para comparar con la derecha
    add t6, gp, t6 	#Me coloco en la posicion de gp en x+1
    lw t3, 0(t6)       # Carga el valor de color desde la direccin calculada en t3
    
    lw t1, corrimiento_niveles
    lw a7, color_blue 
    li t5, 1
    li t4, 2
     	
    bne t1, zero,.siguiente 
    bne t3, a7, .siguiente
    jal level_2
    
    .siguiente:
    bne t1, t5, .siguiente1 
    bne t3, a7, .siguiente1
    jal level_3
     
    .siguiente1:    
    bne t1, t4, .siguiente2
    bne t3, a7, .siguiente2
    jal win
    
    .siguiente2:
    
    #Check si se agarra powerup
    lw t2, color_powerup_speed
    beq t2, t3, undraw_speed
    
    lw t2, color_powerup_add
    beq t2, t3, undraw_add_bomb
    
    lw t2, color_powerup_range
    beq t2, t3, undraw_range          
    
    lw t2, color_enemy_1
    
    beq t2, t3, .traslape
             
    
    bne t3, zero, .right_blocked #Si no es negro, .no_mov, de lo contrario, .else
    
    	
    	
    #----------------Chequea el bloque x-1--------------------
    addi t6, t6, -8         
    lw t3, 0(t6)           

    
    #Check si se agarra powerup
    lw t2, color_powerup_speed
    beq t2, t3, undraw_speed
    
    lw t2, color_powerup_add
    beq t2, t3, undraw_add_bomb
    
    lw t2, color_powerup_range
    beq t2, t3, undraw_range 
    
    lw t2, color_enemy_1
    
    beq t2, t3, .traslape
    	   
    bne t3, zero, .left_blocked 


    
     #----------------Chequea el bloque y-1--------------------

    addi t6, t6, -252         
    lw t3, 0(t6)  
    #beq t3, t2, level_2
   
    #Check si se agarra powerup
    lw t2, color_powerup_speed
    beq t2, t3, undraw_speed
    
    lw t2, color_powerup_add
    beq t2, t3, undraw_add_bomb
    
    lw t2, color_powerup_range
    beq t2, t3, undraw_range 

    lw t2, color_enemy_1
    
    beq t2, t3, .traslape
    	             
    bne t3, zero, .up_blocked 

    
    #----------------Chequea el bloque y+1--------------------

    addi t6, t6, 512         
    lw t3, 0(t6)   


    #Check si se agarra powerup
    lw t2, color_powerup_speed
    beq t2, t3, undraw_speed
    
    lw t2, color_powerup_add
    beq t2, t3, undraw_add_bomb
    
    lw t2, color_powerup_range
    beq t2, t3, undraw_range 
    
    lw t2, color_enemy_1
    
    beq t2, t3, .traslape
    	            
    bne t3, zero, .down_blocked 
    
    .traslape:

   
    jr ra
    

# Function: print_position
# This function prints the current positions 'x' and 'y' of an object in the format:
#   x=<x_position>
#   y=<y_position>
# ###########################
# The function assumes 'player_x' contains the x position and uses a1 for the y position.
# Uses the following conventions internally:
#   a0 is used to pass arguments to syscalls.
#   a7 is used to specify the syscall number.
# Return:
#   void.


print_position:

	addi sp,sp,8
	sw ra,0(sp)
	sw a7,4(sp)

# Imprimir "x="
    li a7, 4                  # Cdigo de syscall para imprimir cadena
    la a0, msg_x              # Cargar la direccin de la cadena "x="
    ecall
    
  
    # Imprimir posx
    li a7, 1                  # Cdigo de syscall para imprimir entero
    lw a0,player_x
    mv a0, a0                 # posx ya est en a0
    ecall

    # Imprimir "\n"
    li a7, 4                  # Cdigo de syscall para imprimir cadena
    la a0, newline            # Cargar la direccin de la cadena "\n"
    ecall

    # Imprimir "y="
    li a7, 4                  # Cdigo de syscall para imprimir cadena
    la a0, msg_y              # Cargar la direccin de la cadena "y="
    ecall

    # Imprimir posy
    li a7, 1                  # Cdigo de syscall para imprimir entero
    lw a0, player_y                 # posy ya est en a1
    ecall

    # Imprimir "\n"
    li a7, 4                   
    la a0, newline            # salto de lnea
    ecall

    # Imprimir "###########################\n"
    li a7, 4
    la a0, separator          
    ecall
    
    lw a0, player_x
    lw a1, player_y
    lw ra,0(sp)
    lw a7,4(sp)
    addi sp,sp,-8
    
    jr ra


#Description: Identifies and creates powerups animation if condition
draw_verification:
	addi sp, sp, -4
	sw ra, 0(sp)
	
	#30,24
	.p_bomba:
		li a0, 30
		li a1, 24
		
		slli t0, a0, 2
		slli t1, a1, 8
		add t0, t0, t1
		add t0, gp, t0
		lw t1, 0(t0)
		beq t1, zero, draw_add_bomb
	#42, 24
	.p_speed:
		li a0, 42
		li a1, 24
		
		slli t0, a0, 2
		slli t1, a1, 8
		add t0, t0, t1
		add t0, gp, t0
		lw t1, 0(t0)
		beq t1, zero, draw_speed
		
	#50,24
	.p_range:
	
		li a0, 50
		li a1, 24
		
		slli t0, a0, 2
		slli t1, a1, 8
		add t0, t0, t1
		add t0, gp, t0
		lw t1, 0(t0)
		beq t1, zero, draw_range
	
	
	
	
	lw ra, 0(sp)
	addi sp, sp, 4
	jr ra

check_timer:
	addi sp, sp, -4
 	sw ra, 0(sp)
	

	li a0, 63
	li a1, 1
	slli t0, a0, 2
	slli t1, a1, 8
	add t0, t0, t1
	add t0, gp, t0
	lw t1, 0(t0)
	
	lw t2, color_piel
	beq t2, t1, game_over
    	
    	lw ra, 0(sp)
 	addi sp, sp, 4
	jr ra	
# Function: main_game_loop
# This function is the main game loop of the game when playing
#	The function does not have parameters, but due to speed internally uses the following conventions
#		s0 stores the p1 dir
#		s1 stores the p2 dir
#		s2 stores thel ball x velocity
#		s3 stores the ball y velocity
#		s4 stores the player 1 paddle position
#		s5 stores the player 2 paddle position
#		s6 stores the ball x position
# 		s7 stores the ball y position
# Return:
# 	void.
main_game_loop:
	.draw_objects:
		
		jal draw_verification		 
		jal timer	
		jal draw_map_elements		
		jal barreras_laterales	
		jal check_timer		
		#movimiento player
		lw a0, player_x
		lw a1, player_y
		lw a2, color_red
		mv a3, s0
						
		jal draw_paddle
		sw a0, player_x, t0 
		sw a1, player_y, t0		
						
		lw a0, enemy_1_1_x
		lw a1, enemy_1_1_y
		lw a2, color_enemy_1
		mv a3, s1
		jal draw_enemies
		sw a1, enemy_1_1_y, t6
		sw a0, enemy_1_1_x, t6 

		#Movimiento del enemigo 2
		lw a0, enemy_1_2_x
		lw a1, enemy_1_2_y
		lw a2, color_enemy_1
		mv a3, s1
		jal draw_enemies
		sw a1, enemy_1_2_y, t6
		sw a0, enemy_1_2_x, t6
		
		#Movimiento del enemigo 3
		lw a0, enemy_1_3_x
		lw a1, enemy_1_3_y
		lw a2, color_enemy_1
		mv a3, s1
		jal draw_enemies
		sw a0, enemy_1_3_x, t6 
		sw a1, enemy_1_3_y, t6
		
		li s0, MOV_STAY
		li s1, MOV_STAY
		
		lw a0, player_x
		lw a1, player_y				
		
		#detecto colision jugador vs montruo
		
		lw t0, enemy_1_3_x
		lw t1, enemy_1_3_y
		bne a0, t0, .adelante1
		bne a1, t1, .adelante1
		li t0, 3
		li t1, 6
		sw t0, player_x, t2 
		sw t1, player_y, t2

		jal erase_life	
			
		.adelante1:
		lw a0, player_x
		lw a1, player_y
			
		lw t0, enemy_1_2_x
		lw t1, enemy_1_2_y
		bne a0, t0, .adelante2
		bne a1, t1, .adelante2
		li t0, 3
		li t1, 6
		sw t0, player_x, t2 
		sw t1, player_y, t2
		jal erase_life
				
		.adelante2:
				
		lw a0, player_x
		lw a1, player_y

			
		lw t0, enemy_1_1_x
		lw t1, enemy_1_1_y
		bne a0, t0, .adelante3
		bne a1, t1, .adelante3
		li t0, 3
		li t1, 6
		sw t0, player_x, t2 
		sw t1, player_y, t2

		jal erase_life		
		.adelante3:
		
		lw t4, timer_invulnerability
 		addi t4,t4,1
 		sw t4, timer_invulnerability, t5
		
		#hago el temporizador de la bomba
		lw t0, bomb_active
		li t1, 1
		bne t0, t1, .not_reset_bomb
		jal temporizador
		
		lw a0, bomb_pos_x
		lw a1, bomb_pos_y
		sw a0, bomb_pos_x, t2
		sw a1, bomb_pos_y, t2
		lw a2, color_gray
		jal draw_point
		
		
		#temporizador bomba2
		li t1, 1
		lw t0, take_bomb
		bne t1, t0, .not_count
			
		lw t0, bomb_active_2
		li t1, 1
		bne t0, t1, .not_count
		#jal temporizador_2
		
		lw a0, bomb_pos_x_2
		lw a1, bomb_pos_y_2
		sw a0, bomb_pos_x_2, t2
		sw a1, bomb_pos_y_2, t2
		lw a2, color_gray
		jal draw_point
		
		.not_count:	
			
			lw t0, contador
			li t1, 30
			bge t1, t0, .not_reset_bomb
			sw zero, contador, t1
			li t0, 1
			sw t0, bomb_erase, t1
			lw a0, bomb_pos_x
			lw a1, bomb_pos_y
			lw a2, color_black
			jal draw_box
										
				#se pintan los poder de fuego																																
				lw a2, color_orange
				
				lw t3, take_range
				bne t3, zero,.more_range 
								
				addi a0,a0,1
				jal draw_box
					
				lw a0, bomb_pos_x
				lw a1, bomb_pos_y
				addi a0,a0,-1
				jal draw_box

				lw a0, bomb_pos_x
				lw a1, bomb_pos_y
				addi a1,a1,-1
				jal draw_box
				
				lw a0, bomb_pos_x
				lw a1, bomb_pos_y
				addi a1,a1,1
				jal draw_box
																
				#poder de fuego bomba_2
				
				li t1, 1
				lw t0, take_bomb				
				bne t1, t0, .no_place_bomb_2
								
				lw t0, bomb_active_2
				li t1, 1
				bne t0, t1, .no_place_bomb_2
				
				lw a2, color_orange
				
				#lw t3, take_range
				#bne t3, zero,.more_range
				
				li t2, 1
				sw t2, bomb_erase_2, t1
				lw a0, bomb_pos_x_2
				lw a1, bomb_pos_y_2
				lw a2, color_orange
				jal draw_box
								
				addi a0,a0,1
				jal draw_box
					
				lw a0, bomb_pos_x_2
				lw a1, bomb_pos_y_2
				addi a0,a0,-1
				jal draw_box

				lw a0, bomb_pos_x_2
				lw a1, bomb_pos_y_2
				addi a1,a1,-1
				jal draw_box
				
				lw a0, bomb_pos_x_2
				lw a1, bomb_pos_y_2
				addi a1,a1,1
				jal draw_box
				
				.no_place_bomb_2:
				j .explosion_collision
				
				
				.more_range:
				addi a0,a0,1
				jal draw_box
				addi a0, a0, 1
				jal draw_box
						
				lw a0, bomb_pos_x
				lw a1, bomb_pos_y
				addi a0,a0,-1
				jal draw_box
				addi a0, a0, -1
				jal draw_box
	
				lw a0, bomb_pos_x
				lw a1, bomb_pos_y
				addi a1,a1,-1
				jal draw_box
				addi a1, a1, -1
				jal draw_box
					
				lw a0, bomb_pos_x
				lw a1, bomb_pos_y
				addi a1,a1,1
				jal draw_box
				addi a1, a1, 1
				jal draw_box
					
				# aumento de rango bomba 2
				li t1, 1
				lw t0, take_bomb				
				bne t1, t0, .no_place_bomb_2_fire
								
				lw t0, bomb_active_2
				li t1, 1
				bne t0, t1, .no_place_bomb_2_fire
				
				lw a0, bomb_pos_x_2
				lw a1, bomb_pos_y_2		
										
				addi a0,a0,1
				jal draw_box
				addi a0, a0, 1
				jal draw_box
				
				lw a0, bomb_pos_x_2
				lw a1, bomb_pos_y_2
										
				addi a0,a0,-1
				jal draw_box
				addi a0, a0, -1
				jal draw_box
	
				lw a0, bomb_pos_x_2
				lw a1, bomb_pos_y_2
				addi a1,a1,-1
				jal draw_box
				addi a1, a1, -1
				jal draw_box
					
				lw a0, bomb_pos_x_2
				lw a1, bomb_pos_y_2
				addi a1,a1,1
				jal draw_box
				addi a1, a1, 1
				jal draw_box
				
				.no_place_bomb_2_fire:
				
				.explosion_collision:
					lw a0, player_x
					lw a1, player_y
					
					slli t0, a0, 2
					slli t1, a1, 8
					add t0, t0, t1
					add t0, gp, t0
					lw t1, 0(t0)
					
					lw t2, color_orange
					beq t2, t1, .respawn
					j .siga4				
												
								
				.respawn:
					lw t4, timer_invulnerability
					li t3, 100
					bge t3, t4, .siga5
					li t0, 3
					li t1, 6
					sw t0, player_x, t2
					sw t1, player_y, t2
					jal erase_life
				.siga4:
				# colision enemigo 1
				lw a0, enemy_1_1_x
				lw a1, enemy_1_1_y																				
				lw a2, color_orange
				
				slli t0, a0, 2
				slli t1, a1, 8
				add t0, t0, t1
				add t0, gp, t0
				lw t2, 0(t0)
				
				beq t2, a2, .kill_procedure_1
				j .siga5
				
				.kill_procedure_1:
				
				lw t0, enemy_1_1_x
				lw t1, enemy_1_1_y				
				li t0, 100
				li t1, 100
				sw t0, enemy_1_1_x, t3
				sw t1, enemy_1_1_y, t3
				jal kill_count_enemy
				jal kill_enemy_counter
				lw t3, take_range
				bne t3, zero,.black_range	
				j .siga16
				
				.kill_procedure_2:
				
				lw t0, enemy_1_2_x
				lw t1, enemy_1_2_y				
				li t0, 100
				li t1, 100
				sw t0, enemy_1_2_x, t3
				sw t1, enemy_1_2_y, t3
				jal kill_count_enemy
				jal kill_enemy_counter
				lw t3, take_range
				bne t3, zero,.black_range
				j .siga16
				
				.kill_procedure_3:
				
				lw t0, enemy_1_3_x
				lw t1, enemy_1_3_y				
				li t0, 100
				li t1, 100
				sw t0, enemy_1_3_x, t3
				sw t1, enemy_1_3_y, t3
				jal kill_count_enemy
				jal kill_enemy_counter
				lw t3, take_range
				bne t3, zero,.black_range
				j .siga16
				
				.siga5:
				#colision enemigo 2
				lw a0, enemy_1_2_x
				lw a1, enemy_1_2_y																				
				lw a2, color_orange
				
				slli t0, a0, 2
				slli t1, a1, 8
				add t0, t0, t1
				add t0, gp, t0
				lw t2, 0(t0)
				
				beq t2, a2, .kill_procedure_2
				
				#colision enemigo 3
				lw a0, enemy_1_3_x
				lw a1, enemy_1_3_y																				
				lw a2, color_orange
				
				slli t0, a0, 2
				slli t1, a1, 8
				add t0, t0, t1
				add t0, gp, t0
				lw t2, 0(t0)
				
				beq t2, a2, .kill_procedure_3
				
				.black_range:
				# Delay here
				li t0, 55000
				delay_loop_black: 
				addi t0, t0, -1
				bnez t0, delay_loop_black
	
				# Cambiar color a negro y redibujar puntos
					lw a0, bomb_pos_x
					lw a1, bomb_pos_y
					lw a2, color_black
					addi a0,a0,1
					jal draw_box
					addi a0, a0,1
					jal draw_box
					lw a0, bomb_pos_x
					lw a1, bomb_pos_y
					addi a0,a0,-1
					jal draw_box
					addi a0, a0, -1
					jal draw_box
					lw a0, bomb_pos_x
					lw a1, bomb_pos_y
					addi a1,a1,-1
					jal draw_box
					addi a1, a1, -1
					jal draw_box
					lw a0, bomb_pos_x
					lw a1, bomb_pos_y
					addi a1,a1,1
					jal draw_box
					addi a1, a1, 1
					jal draw_box
					
					sw zero, bomb_active, t3
					
					li t1, 1
					lw t2, take_bomb				
					bne t1, t2, .no_place_bomb_two
					
					lw t2, bomb_active_2
					li t1, 1
					bne t2, t1, .no_place_bomb_two
										
					lw a0, bomb_pos_x_2
					lw a1, bomb_pos_y_2
					lw a2, color_black
					addi a0,a0,1
					jal draw_box
					addi a0, a0,1
					jal draw_box
					lw a0, bomb_pos_x_2
					lw a1, bomb_pos_y_2
					addi a0,a0,-1
					jal draw_box
					addi a0, a0, -1
					jal draw_box
					lw a0, bomb_pos_x_2
					lw a1, bomb_pos_y_2
					addi a1,a1,-1
					jal draw_box
					addi a1, a1, -1
					jal draw_box
					lw a0, bomb_pos_x_2
					lw a1, bomb_pos_y_2
					addi a1,a1,1
					jal draw_box
					addi a1, a1, 1
					jal draw_box
					
					sw zero, bomb_active_2, t3
					
					.no_place_bomb_two:
					
					j .not_reset_bomb
					
				
				.siga16:
				# Insertar delay aqu
				li t0, 55000
				delay_loop: 
				addi t0, t0, -1
				bnez t0, delay_loop

				# Cambiar color a negro y redibujar puntos
				lw a0, bomb_pos_x
				lw a1, bomb_pos_y
				lw a2, color_black
				addi a0,a0,1
				jal draw_box
				lw a0, bomb_pos_x
				lw a1, bomb_pos_y
				addi a0,a0,-1
				jal draw_box
				lw a0, bomb_pos_x
				lw a1, bomb_pos_y
				addi a1,a1,-1
				jal draw_box
				lw a0, bomb_pos_x
				lw a1, bomb_pos_y
				addi a1,a1,1
				jal draw_box
				
				sw zero, bomb_active, t1
				
				#bomba 2 borrar fuego
				
				li t1, 1
				lw t2, take_bomb				
				bne t1, t2, .no_place_bomb_two_2
					
				lw t2, bomb_active_2
				li t1, 1
				bne t2, t1, .no_place_bomb_two_2
				
				lw a0, bomb_pos_x_2
				lw a1, bomb_pos_y_2
				lw a2, color_black
				addi a0,a0,1
				jal draw_box
				lw a0, bomb_pos_x_2
				lw a1, bomb_pos_y_2
				addi a0,a0,-1
				jal draw_box
				lw a0, bomb_pos_x_2
				lw a1, bomb_pos_y_2
				addi a1,a1,-1
				jal draw_box
				lw a0, bomb_pos_x_2
				lw a1, bomb_pos_y_2
 				addi a1,a1,1
				jal draw_box
				
				sw zero, bomb_active_2, t1
				
				.no_place_bomb_two_2:
						
		.not_reset_bomb:
		#.not_reset_bomb_2:


# Wait and read inputs
	.begin_standby:
		li t0, 2 # A counter is loaded for an aprox 50ms delay
	
	.standby:
		blez t0, .end_standby
		
		# syscall for pausing 10 ms
		lw t5, take_speed
		bne t5, zero, .more_speed
		li a0, 50
		li a7, 32
		ecall	
		j .follow_thru
		.more_speed:
			li a0, 10
			li a7, 32
			ecall	
			
		.follow_thru:
		addi t0, t0, -1
		
		# check for a key press
		lw t1, KEY_STATUS_ADDRESS
		blez t1, .standby
		
		jal adjust_dir
		sw zero, KEY_STATUS_ADDRESS, t1 # Clean the state that a key has been pressed


		
	.end_standby:
		#jal check_color_collision
		j .draw_objects

# Function: adjust_dir
# Parameters:
#	None.
# Return:
#	void.
adjust_dir:


	lw t0, KEY_INPUT_ADDRESS
	
	.adjust_dir_left_up:
		li t1, ASCII_W
		bne t0, t1, .adjust_dir_left_down
		li s0, MOV_UP
		j .adjust_dir_done
	
	.adjust_dir_left_down:
		li t1, ASCII_S
		bne t0, t1, .adjust_dir_left_left
		li s0, MOV_DOWN
		j .adjust_dir_done

	.adjust_dir_left_left:
		li t1, ASCII_A
		bne t0, t1, .adjust_dir_left_right
		li s0, MOV_LEFT
		j .adjust_dir_done
	
	.adjust_dir_left_right:
		li t1, ASCII_D
		bne t0, t1, .place_bomb
		li s0, MOV_RIGHT
		j .adjust_dir_done
		
		
	.place_bomb:
		li t1, ASCII_T
		bne t0, t1, .place_bomb_2
		li s0, draw_bomb
		j .adjust_dir_done
		
	.place_bomb_2:
		li t1, ASCII_Y
		bne t0, t1, .adjust_dir_none
		li s0, draw_bomb_2
		j .adjust_dir_done
		
				
	.adjust_dir_none:
		# This section is kept as a case point if the player didn't press a valid option
	
	.adjust_dir_done:
		jr ra

	#TEMPORIZADOR DE LA BOMBA
temporizador:
		
	addi sp, sp, -4
	sw ra, 0(sp)
	lw t0, contador
	addi t0, t0, 1
	sw t0, contador, t1
	lw ra, 0(sp)
	addi sp, sp, 4
	jr ra
	
temporizador_2:
		
	addi sp, sp, -4
	sw ra, 0(sp)
	lw t0, contador
	addi t0, t0, 1
	sw t0, contador, t1
	lw ra, 0(sp)
	addi sp, sp, 4
	jr ra			
	
timer:
	addi sp, sp, -4
 	sw ra, 0(sp)		
 	
	lw t6, timer_position_x
	li a1, 1	
	lw a2, color_piel
	lw t1, timer_movement
	addi t1,t1,1
	
	#Este es el registro timer
	li t2, 100
	mv a0, t6 
	sw t1, timer_movement, t3
	bne t2, t1, .no	
	sw zero, timer_movement, t3
	addi t6, t6, 1
	jal draw_point	
	.no:
	sw t6, timer_position_x, t3
	
	lw ra, 0(sp)
 	addi sp, sp, 4
	jr ra		

invulnerabilidad:
	addi sp, sp, -4
 	sw ra, 0(sp)
 	
 	lw t1, timer_movement
	addi t1,t1,1
	li t2, 50
 	sw t1, timer_movement, t3
	bne t2, t1, .invulnerability
 	
 	.invulnerability:
 	
 	lw ra, 0(sp)
 	addi sp, sp, 4
	jr ra

# Function: draw_paddle
# Parameters:
#	a0: paddle x position
#	a1: paddle top y position
#	a2: paddle color
#	a3: paddle direction
# Return:
#	a0: new x position
#	a1: new y position
#	a2: direction of the paddle
draw_paddle:
    addi sp, sp -20
    sw ra, 0(sp)
    sw s0, 4(sp)
    sw s1, 8(sp)
    sw s2, 12(sp)
    sw s3, 16(sp)

    mv s0, a0
    mv s1, a1
    mv s2, a2
    mv s3, a3
    
    jal check_color_collision

    	
    li t0, MOV_STAY 
    beq t0, s3, .no_mov 

    li t0, MOV_UP
    beq t0, s3, .up
    
    li t0, MOV_DOWN
    beq t0, s3, .down
    
    li t0, MOV_RIGHT
    beq t0, s3, .right
    
    li t0, MOV_LEFT
    beq t0, s3, .left
    
    li t0, draw_bomb
    beq t0, s3, .bomb
    
    li t0, draw_bomb_2
    beq t0, s3, .bomb_2
   
    #The default case is the up movement
             
    .up: 
        #erase bottom point
        mv a0, s0 #cargo x
        mv a1, s1 # cargo y
        lw a2, color_black
        jal draw_point
        li t0, 4
        beq s1, t0, .no_mov
        addi s1, s1, -1
        j .move
            
    .down:
        #erase top point
        mv a0, s0
        mv a1, s1
        lw a2, color_black
        jal draw_point 
        
        li t0, 29
        beq s1, t0, .no_mov
        addi s1, s1, 1
        j .move

    .left: 
        #erase left vertical
        mv a0, s0
        mv a1, s1 
        lw a2, color_black
        jal draw_point
        
        li t0, 1
        beq a0, t0, .no_mov
        addi s0, s0, -1
        j .move
            
    .right:
        #erase right vertical
        mv a0, s0
        mv a1, s1
        lw a2, color_black
        jal draw_point
        
        li t0, 59
        beq s0, t0, .no_mov
        addi s0, s0, 1
        j .move
	
    .bomb:
    #place bomb
	lw t0, bomb_active
	li t1, 1
	beq t0, t1, .no_bomb

        sw a0, bomb_pos_x, t1 
        sw a1, bomb_pos_y, t1    
        lw a2, color_gray
        jal draw_point
	li t0, 1
	sw t0, bomb_active, t1

	j .no_bomb
     
	
	#erase bomb
    .erase_bomb:
    		lw t0, bomb_erase
		li t1, 1
		bne t0, t1, .no_bomb
		
		sw zero, bomb_erase, t1
    
		lw a0, bomb_pos_x
		lw a1, bomb_pos_y
		lw a2, color_orange
		addi a1, a1, 1
		jal draw_point
		
		lw a0, bomb_pos_x
		lw a1, bomb_pos_y
		addi a1, a1, -1
		jal draw_point
		
		lw a0, bomb_pos_x
		lw a1, bomb_pos_y
		addi a0,a0,1
		jal draw_point
		
		lw a0, bomb_pos_x
		lw a1, bomb_pos_y
		addi a0,a0,-1
		jal draw_point
		
		j .no_bomb
				
.bomb_2:
    #place bomb
	lw t0, bomb_active_2
	li t1, 1
	beq t0, t1, .no_bomb

        sw a0, bomb_pos_x_2, t1 
        sw a1, bomb_pos_y_2, t1    
        lw a2, color_gray
        jal draw_point
	li t0, 1
	sw t0, bomb_active_2, t1

	j .no_bomb
	
.erase_bomb_2:
    		lw t0, bomb_erase_2
		li t1, 1
		bne t0, t1, .no_bomb
		
		sw zero, bomb_erase_2, t1
    
		lw a0, bomb_pos_x_2
		lw a1, bomb_pos_y_2
		lw a2, color_orange
		addi a1, a1, 1
		jal draw_point
		
		lw a0, bomb_pos_x_2
		lw a1, bomb_pos_y_2
		addi a1, a1, -1
		jal draw_point
		
		lw a0, bomb_pos_x_2
		lw a1, bomb_pos_y_2
		addi a0,a0,1
		jal draw_point
		
		lw a0, bomb_pos_x_2
		lw a1, bomb_pos_y_2
		addi a0,a0,-1
		jal draw_point

	.no_bomb:   

    
     .no_mov:
        #set the return value to MOV_STAY
        li s3, MOV_STAY	
	j .move
		
    .up_blocked:
    
	    li t0, MOV_STAY 
	    beq t0, s3, .no_mov 
	    
	    li t0, MOV_DOWN
	    beq t0, s3, .down
	    
	    li t0, MOV_RIGHT
	    beq t0, s3, .right
	    
	    li t0, MOV_LEFT
	    beq t0, s3, .left	
	    
	    li t0, draw_bomb
    	    beq t0, s3, .bomb	
    	    
    	    li t0, draw_bomb_2
    	    beq t0, s3, .bomb_2  
	    
    	    j .move
	
    .down_blocked:
	    li t0, MOV_STAY 
	    beq t0, s3, .no_mov 
	
	    li t0, MOV_UP
	    beq t0, s3, .up
	    
	    
	    li t0, MOV_RIGHT
	    beq t0, s3, .right
	    
	    li t0, MOV_LEFT
	    beq t0, s3, .left
	    
	    li t0, draw_bomb
    	    beq t0, s3, .bomb		   
	   
	   li t0, draw_bomb_2
    	   beq t0, s3, .bomb_2
    	    j .move
		
		
    .left_blocked:
	    li t0, MOV_STAY 
	    beq t0, s3, .no_mov 
	
	    li t0, MOV_UP
	    beq t0, s3, .up
	    
	    li t0, MOV_DOWN
	    beq t0, s3, .down
	    
	    li t0, MOV_RIGHT
	    beq t0, s3, .right	
	    
	    li t0, draw_bomb
    	    beq t0, s3, .bomb	
    	    
    	    li t0, draw_bomb_2
    	    beq t0, s3, .bomb_2	    
	    j .move
	    
	
    .right_blocked:
    	    li t0, MOV_STAY 
	    beq t0, s3, .no_mov 
	
	    li t0, MOV_UP
	    beq t0, s3, .up
	    
	    li t0, MOV_DOWN
	    beq t0, s3, .down
	    
	    li t0, MOV_LEFT
	    beq t0, s3, .left
	    
	    li t0, draw_bomb
    	    beq t0, s3, .bomb	
    	    
    	    li t0, draw_bomb_2
    	    beq t0, s3, .bomb_2
  		
    .move:

        mv a0, s0
        mv a1, s1
        lw a2, color_red
        li t0, PADDLE_LENGTH
        add a3, a1, t0
        jal draw_vertical_line
    # The return values of the new y-top position
    mv a0, s0
    mv a1, s1
    mv a2, s3

    lw ra, 0(sp)
    lw s0, 4(sp)
    lw s1, 8(sp)
    lw s2, 12(sp)
    lw s3, 16(sp)
    addi sp, sp 20
    
    jr ra			
    
    						
   generate_random_direction:
    li a7, 42          
    li a0,0           
    li a1,5
    ecall         
    mv a3, a0 #La direccion se guarda en a3
    jr ra	
 
 draw_win:
	addi sp, sp, -4
	sw ra, 0(sp)
	
	li a0, 22
	li a1, 2
	li a3, 15
	lw a2, color_black
	jal draw_vertical_line
	
	li a0, 41
	li a1, 2
	li a3, 15
	lw a2, color_black
	jal draw_vertical_line
	
	li a0, 24
	li a1, 16
	li a3, 17
	lw a2, color_black
	jal draw_vertical_line

	li a0, 25
	li a1, 17
	li a3, 18
	lw a2, color_black
	jal draw_vertical_line
	
	li a0, 23
	li a1, 15
	li a3, 16
	lw a2, color_black
	jal draw_vertical_line
	
	li a0, 24
	li a1, 16
	li a3, 17
	lw a2, color_black
	jal draw_vertical_line

	li a0, 25
	li a1, 17
	li a3, 18
	lw a2, color_black
	jal draw_vertical_line

	li a0, 40
	li a1, 15
	li a3, 16
	lw a2, color_black
	jal draw_vertical_line
	
	li a0, 39
	li a1, 16
	li a3, 17
	lw a2, color_black
	jal draw_vertical_line

	li a0, 38
	li a1, 17
	li a3, 18
	lw a2, color_black
	jal draw_vertical_line
	
	li a0, 22
	li a3, 41
	li a1, 2
	jal draw_horizontal_line
	
	li a0, 25
	li a3, 28
	li a1, 18
	jal draw_horizontal_line
	
	li a0, 35
	li a3, 38
	li a1, 18
	jal draw_horizontal_line
	
	li a0, 22
	li a3, 41
	li a1, 2
	jal draw_horizontal_line
	
	li a0, 26
	li a3, 29
	li a1, 26
	jal draw_horizontal_line
	
	li a0, 34
	li a3, 37
	li a1, 26
	jal draw_horizontal_line
	
	li a0, 25
	li a3, 38
	li a1, 29
	jal draw_horizontal_line
	
	li a0, 25
	li a1, 27
	li a3, 29
	lw a2, color_black
	jal draw_vertical_line
	
	li a0, 38
	li a1, 27
	li a3, 29
	lw a2, color_black
	jal draw_vertical_line
	
	li a0, 29
	li a1, 19
	li a3, 25
	lw a2, color_black
	jal draw_vertical_line
	
	li a0, 34
	li a1, 19
	li a3, 25
	lw a2, color_black
	jal draw_vertical_line
	
	li a0, 18
	li a1, 4
	li a3, 11
	lw a2, color_black
	jal draw_vertical_line

	li a0, 45
	li a1, 4
	li a3, 11
	lw a2, color_black
	jal draw_vertical_line
	
	li a0, 18
	li a3, 21
	li a1, 4
	jal draw_horizontal_line
	
	li a0, 42
	li a3, 45
	li a1, 4
	jal draw_horizontal_line
	
	li a0, 19
	li a3, 21
	li a1, 12
	jal draw_horizontal_line

	li a0, 42
	li a3, 44
	li a1, 12
	jal draw_horizontal_line
	
	li a0, 19
	li a1, 11
	jal draw_point
	
	li a0, 44
	li a1, 11
	jal draw_point
	
	lw a2, color_yellow
	
	li a0, 26
	li a3, 37
	li a1, 27
	jal draw_horizontal_line

	li a0, 26
	li a3, 37
	li a1, 28
	jal draw_horizontal_line
	
	li a0, 30
	li a1, 3
	li a3, 26
	jal draw_vertical_line
	
	li a0, 31
	li a1, 3
	li a3, 26
	jal draw_vertical_line
	
	li a0, 32
	li a1, 3
	li a3, 26
	jal draw_vertical_line
	
	li a0, 33
	li a1, 3
	li a3, 26
	jal draw_vertical_line
	
	li a0, 29
	li a1, 3
	li a3, 18
	jal draw_vertical_line
	
	li a0, 34
	li a1, 3
	li a3, 18
	jal draw_vertical_line
	
	li a0, 26
	li a1, 3
	li a3, 17
	jal draw_vertical_line
	
	li a0, 27
	li a1, 3
	li a3, 17
	jal draw_vertical_line

	li a0, 28
	li a1, 3
	li a3, 17
	jal draw_vertical_line
	
	li a0, 35
	li a1, 3
	li a3, 17
	jal draw_vertical_line
	
	li a0, 36
	li a1, 3
	li a3, 17
	jal draw_vertical_line

	li a0, 37
	li a1, 3
	li a3, 17
	jal draw_vertical_line
	
	li a0, 25
	li a1, 3
	li a3, 16
	jal draw_vertical_line
	
	li a0, 38
	li a1, 3
	li a3, 16
	jal draw_vertical_line
	
	li a0, 24
	li a1, 3
	li a3, 15
	jal draw_vertical_line

	li a0, 26
	li a1, 3
	li a3, 15
	jal draw_vertical_line
	
	li a0, 23
	li a1, 3
	li a3, 14
	jal draw_vertical_line
	
	li a0, 40
	li a1, 3
	li a3, 14
	jal draw_vertical_line
	
	li a0, 39
	li a1, 3
	li a3, 15
	jal draw_vertical_line
	
	li a0, 24
	li a1, 4
	li a3, 11
	lw a2, color_white
	jal draw_vertical_line
	
	li a0, 25
	li a1, 4
	li a3, 11
	lw a2, color_white
	jal draw_vertical_line
	
	li a0, 39
	li a1, 3
	li a3, 15
	lw a2, color_orange
	jal draw_vertical_line
	
	li a0, 40
	li a1, 3
	li a3, 14
	lw a2, color_orange
	jal draw_vertical_line
	
	li a0, 38
	li a1, 16
	jal draw_point

	li a0, 37
	li a1, 17
	jal draw_point
	
li a0, 0
	li a1, 0
	li a3, 31
	lw a2, color_dark_blue
	jal draw_vertical_line
	
	li a0, 1
	li a1, 0
	li a3, 31
	lw a2, color_dark_blue
	jal draw_vertical_line
	
	li a0, 2
	li a1, 0
	li a3, 31
	lw a2, color_white
	jal draw_vertical_line

	li a0, 3
	li a1, 0
	li a3, 31
	lw a2, color_white
	jal draw_vertical_line
	
	li a0, 4
	li a1, 0
	li a3, 31
	lw a2, color_red
	jal draw_vertical_line
	
	li a0, 5
	li a1, 0
	li a3, 31
	lw a2, color_red
	jal draw_vertical_line
	
li a0, 63
	li a1, 0
	li a3, 31
	lw a2, color_red
	jal draw_vertical_line
	
	li a0, 62
	li a1, 0
	li a3, 31
	lw a2, color_red
	jal draw_vertical_line
	
	li a0, 61
	li a1, 0
	li a3, 31
	lw a2, color_white
	jal draw_vertical_line

	li a0, 60
	li a1, 0
	li a3, 31
	lw a2, color_white
	jal draw_vertical_line
	
	li a0, 59
	li a1, 0
	li a3, 31
	lw a2, color_dark_blue
	jal draw_vertical_line
	
	li a0, 58
	li a1, 0
	li a3, 31
	lw a2, color_dark_blue
	jal draw_vertical_line

	lw ra, 0(sp)
	addi sp, sp, 4
	jr ra
 
 white_board:
	lw t0, color_gray
	li t1, TOTAL_PIXELS
	li t2, FOUR_BYTES
	
	.start_white_loop:
		sub t1, t1, t2
		add t3, t1, gp
		sw t0, (t3)
		beqz t1, .end_white_loop
		j .start_white_loop
		
	.end_white_loop:
	
	jr ra
 
 draw_portal_2:
 	addi sp, sp, -4
 	sw ra, 0(sp)
 	
 	li a0, 17
 	li a1, 12
 	li a3, 14
 	lw a2, color_cyan
 	jal draw_vertical_line
 	
 	li a0, 21
 	jal draw_vertical_line
 	
 	
  	li a0, 18
 	li a1, 11
 	li a3, 20
 	jal draw_horizontal_line
 	
 	li a1, 15
 	jal draw_horizontal_line
 	
 	li a0, 18
 	li a1, 12
 	lw a2, color_blue
 	jal draw_point
 	
 	li a0, 20
 	jal draw_point
 	
 	li a1, 14
 	jal draw_point
 	
 	li a0, 18
 	jal draw_point
 	
 	li a0, 19
 	li a1, 13
 	jal draw_point
 	
 	li a0, 19
 	li a1, 12
 	lw a2, color_cyan
 	jal draw_point
 	
 	li a1, 14
 	jal draw_point
 	
 	li a0, 18
 	li a1, 13
 	jal draw_point
 	
 	li a0, 20
 	jal draw_point
 	
 																																					
 	lw ra, 0(sp)
 	addi sp, sp, 4
 	j .back	   	
 	   		   	
 	   		   		   		   	
 draw_portal:
 	addi sp, sp, -4
 	sw ra, 0(sp)	
 	
 	li a0, 18
 	li a1, 12
 	lw a2, color_blue
 	jal draw_point
 																																					
 	lw ra, 0(sp)
 	addi sp, sp, 4
 	j .back   		


	
	
    	#lw t1, enemy_movement
        #addi t1,t1,1
       # li t2, 100
        #sw t1, enemy_movement, t0
       #  bne t2, t1, .no_mueva
       # jal generate_random_direction
    #sw zero, enemy_movement, t0 
       				
# Function: draw_enemies
# Parameters:
#	a0: enemy x position
#	a1: enemy top y position
#	a2: enemy color
#	a3: enemy direction
# Return:
#	a0: new x position
#	a1: new y position
#	a2: direction of the enemy	
 draw_enemies:
 addi sp, sp -20
    sw ra, 0(sp)
    sw s0, 4(sp)
    sw s1, 8(sp)
    sw s2, 12(sp)
    sw s3, 16(sp)

    mv s0, a0
    mv s1, a1
    mv s2, a2
    mv s3, a3
  
    jal check_enemy_color_collision
    
    lw t1, enemy_movement
    addi t1,t1,1
    li t2, 100
    sw t1, enemy_movement, t0
    bne t2, t1, .no_mueva
    jal generate_random_direction
    sw zero, enemy_movement, t0
            
    .no_mueva:
    
    li t1, 0 #mov stay
    li t2, 1 #up
    li t3, 2 #down
    li t4, 3 #left
    li t5, 4 #right
    mv t6,a3

    beq t6, t1, .no_mov_enemy 

    beq t6, t2, .up_enemy
    
    beq t6, t3, .down_enemy
    
    beq t6, t5, .right_enemy
    
    beq t6, t4, .left_enemy
   

    #The default case is the up movement
	
        
    .up_enemy: 
    
        #erase bottom point
  
        mv a0, s0 #cargo x
        mv a1, s1 # cargo y
        lw a2, color_black
        jal draw_point
        
        li t6, 5
        beq s1, t6, .no_mov_enemy
        addi s1, s1, -1
        j .move_enemy
            
    .down_enemy:
        #erase top point
        mv a0, s0
        mv a1, s1
        lw a2, color_black
        jal draw_point 
        
        li t6, 29
        beq a1, t6, .no_mov_enemy
        addi s1, s1, 1
        mv a3, s1
        j .move_enemy

    .left_enemy: 
        #erase left vertical
        mv a0, s0
        mv a1, s1 
        lw a2, color_black
        jal draw_point
        
        li t0, 2
        beq a0, t0, .no_mov_enemy
        addi s0, s0, -1
        j .move_enemy
            
    .right_enemy:
        #erase right vertical
        mv a0, s0
        mv a1, s1
        lw a2, color_black
        jal draw_point
        
        li t0, 61
        beq a0, t0, .no_mov_enemy
        addi s0, s0, 1
        j .move_enemy
        

    .no_mov_enemy:
        #set the return value to MOV_STAY
        li s3, MOV_STAY	
	j .move_enemy
	
     .up_enemy_blocked:
            jal generate_random_direction
            mv t6,a3
            li t1, 0 #mov stay
	    li t2, 1 #up
	    li t3, 2 #down
	    li t4, 3 #left
	    li t5, 4 #right

	    beq t6, t1, .no_mov_enemy 
	
	    beq t6, t3, .down_enemy
	   
	    beq t6, t5, .right_enemy
	    
	    beq t6, t4, .left_enemy
	     
	    j .move_enemy

          .down_enemy_blocked:
            jal generate_random_direction
            mv t6,a3
            li t1, 0 #mov stay
	    li t2, 1 #up
	    li t3, 2 #down
	    li t4, 3 #left
	    li t5, 4 #right

	    beq t6, t1, .no_mov_enemy 
	
	    beq t6, t2, .up_enemy
	    

	    beq t6, t5, .right_enemy
	    
	    beq t6, t4, .left_enemy
	     j .move_enemy
     
     .left_enemy_blocked:
         jal generate_random_direction
             mv t6,a3
             li t1, 0 #mov stay
	    li t2, 1 #up
	    li t3, 2 #down
	    li t4, 3 #left
	    li t5, 4 #right

	    beq t6, t1, .no_mov_enemy 
	
	    beq t6, t2, .up_enemy
	    
	    beq t6, t3, .down_enemy
	    
	    beq t6, t5, .right_enemy
	    

	    j .move_enemy
	    
     .right_enemy_blocked:
             jal generate_random_direction
             mv t6,a3
             li t1, 0 #mov stay
	     li t2, 1 #up
	     li t3, 2 #down
	     li t4, 3 #left
	     li t5, 4 #right

	    beq t6, t1, .no_mov_enemy 
	
	    beq t6, t2, .up_enemy
	   
	    beq t6, t3, .down_enemy
	
	    beq t6, t4, .left_enemy

    .move_enemy:

        mv a0, s0
        mv a1, s1
        lw a2, color_enemy_1
        li t0, PADDLE_LENGTH
        add a3, a1, zero
        jal draw_vertical_line


    # The return values of the new y-top position
    mv a0, s0
    mv a1, s1
    mv a2, s3

    lw ra, 0(sp)
    lw s0, 4(sp)
    lw s1, 8(sp)
    lw s2, 12(sp)
    lw s3, 16(sp)
    addi sp, sp 20
    
    jr ra 			
    				
#Function: check_enemy_color_collision
#Parameters:
#	s0: enemy x coordinate  						
#       s1: enemy y coordinate	
check_enemy_color_collision:
	
    #----------------Chequea el bloque x+1--------------------
    slli t4, s0, 2 	#pos x la multiplico por 4          
    slli t5, s1, 8 	#pos y la multiplico por 256         
    add t6, t4, t5 	#Suma para obtener posicion gp

    addi t6,t6,4 	#A la suma, se le suma 4 para comparar con la derecha
    add t6, gp, t6 	#Me coloco en la posicion de gp en x+1
    lw t3, 0(t6)        #Carga el valor de color desde la direccin calculada en t3

    lw t2, color_red
    	
    beq t3, t2, .do_nothing

    
    bne t3, zero, .right_enemy_blocked	#Si no es negro, .no_mov, de lo contrario, .else    	
    	
    #----------------Chequea el bloque x-1--------------------

    addi t6, t6, -8         
    lw t3, 0(t6)

    lw t2, color_red
    beq t3, t2, .do_nothing
        
    bne t3, zero, .left_enemy_blocked  
        
     #----------------Chequea el bloque y-1--------------------
    addi t6, t6, -252         
    lw t3, 0(t6) 
    beq t3, t2, .do_nothing
    #beq t3, t2, .no_collision          
    bne t3, zero, .up_enemy_blocked  
    
    
    #----------------Chequea el bloque y+1--------------------

    addi t6, t6, 512         
    lw t3, 0(t6)
    beq t3, t2, .do_nothing 
       
    bne t3, zero, .down_enemy_blocked   
    
    .do_nothing:
    	   
    jr ra
    						  						
 draw_map_elements:
	
    	addi sp, sp, -4
    	sw ra, 0(sp)
	lw a2, color_white
	# Fila 1
	li a1, 6
	li a0, 4
	jal draw_box
	li a0, 8
	jal draw_box
	li a0, 12
	jal draw_box
	li a0, 16
	jal draw_box
	li a0, 20
	jal draw_box
	li a0, 24
	jal draw_box
	li a0, 28
	jal draw_box
	li a0, 32
	jal draw_box
	li a0, 36
	jal draw_box
	li a0, 40
	jal draw_box
	li a0, 44
	jal draw_box
	li a0, 48
	jal draw_box
	li a0, 52
	jal draw_box
	li a0, 56
	jal draw_box
	
	# Fila 2
	li a1, 10
	li a0, 4
	jal draw_box
	li a0, 8
	jal draw_box
	li a0, 12
	jal draw_box
	li a0, 16
	jal draw_box
	li a0, 20
	jal draw_box
	li a0, 24
	jal draw_box
	li a0, 28
	jal draw_box
	li a0, 32
	jal draw_box
	li a0, 36
	jal draw_box
	li a0, 40
	jal draw_box
	li a0, 44
	jal draw_box
	li a0, 48
	jal draw_box
	li a0, 52
	jal draw_box
	li a0, 56
	jal draw_box
	
	# Fila 3
	li a1, 14
	li a0, 4
	jal draw_box
	li a0, 8
	jal draw_box
	li a0, 12
	jal draw_box
	li a0, 16
	jal draw_box
	li a0, 20
	jal draw_box
	li a0, 24
	jal draw_box
	li a0, 28
	jal draw_box
	li a0, 32
	jal draw_box
	li a0, 36
	jal draw_box
	li a0, 40
	jal draw_box
	li a0, 44
	jal draw_box
	li a0, 48
	jal draw_box
	li a0, 52
	jal draw_box
	li a0, 56
	jal draw_box
	
	# Fila 4
	li a1, 18
	li a0, 4
	jal draw_box
	li a0, 8
	jal draw_box
	li a0, 12
	jal draw_box
	li a0, 16
	jal draw_box
	li a0, 20
	jal draw_box
	li a0, 24
	jal draw_box
	li a0, 28
	jal draw_box
	li a0, 32
	jal draw_box
	li a0, 36
	jal draw_box
	li a0, 40
	jal draw_box
	li a0, 44
	jal draw_box
	li a0, 48
	jal draw_box
	li a0, 52
	jal draw_box
	li a0, 56
	jal draw_box
	
	# Fila 5
	li a1, 22
	li a0, 4
	jal draw_box
	li a0, 8
	jal draw_box
	li a0, 12
	jal draw_box
	li a0, 16
	jal draw_box
	li a0, 20
	jal draw_box
	li a0, 24
	jal draw_box
	li a0, 28
	jal draw_box
	li a0, 32
	jal draw_box
	li a0, 36
	jal draw_box
	li a0, 40
	jal draw_box
	li a0, 44
	jal draw_box
	li a0, 48
	jal draw_box
	li a0, 52
	jal draw_box
	li a0, 56
	jal draw_box
	
	# Fila 6
	li a1, 26
	li a0, 4
	jal draw_box
	li a0, 8
	jal draw_box
	li a0, 12
	jal draw_box
	li a0, 16
	jal draw_box
	li a0, 20
	jal draw_box
	li a0, 24
	jal draw_box
	li a0, 28
	jal draw_box
	li a0, 32
	jal draw_box
	li a0, 36
	jal draw_box
	li a0, 40
	jal draw_box
	li a0, 44
	jal draw_box
	li a0, 48
	jal draw_box
	li a0, 52
	jal draw_box
	li a0, 56
	jal draw_box


   	lw ra, 0(sp)
    	addi sp, sp, 4
    	jr ra												
    																								
	draw_box:
 	addi sp, sp, -12
 	sw ra, 0(sp)
 	sw a0, 4(sp)
 	sw a1, 8(sp)
 	
 	jal draw_point
 	
  	#4,6 -> 5,6
 	addi a0, a0, 1
 	jal draw_point
 	
  	lw a0, 4(sp)
 	lw a1, 8(sp)
 	#4,6 -> 4,7
 	addi a1, a1, 1
 	jal draw_point
 
  	lw a0, 4(sp)
 	lw a1, 8(sp)	
 	#4,6 -> 5,7
 	addi a0, a0, 1
 	addi a1, a1, 1
 	jal draw_point
  
 	lw ra, 0(sp)
  	lw a0, 4(sp)
 	lw a1, 8(sp)
 	addi sp, sp, 12
 	jr ra			
							

		
	

	
		
# Function: draw_point
# Parameters:
#	a0: x coordinate
#	a1: y coordinate
#	a2: color of the point
# Return
#	void
draw_point:
	li t0, 6	
	sll t0, a1, t0 #Due to the size of the screen, multiply y coordinate by 64 (length of the field)
	add t1, a0, t0
	li t0, 2
	sll t1, t1, t0 # Multiply the resulting coordinate by 4
	add t1, t1, gp
	sw a2, (t1)
	jr ra

	

# Function: draw_horizontal_line
# Parameters:
#	a0: starting x coordinate
#	a1: y coordinate
#	a2: color of the line
#	a3: ending x coordinate
# Return
#	void
draw_horizontal_line:
	
	addi sp, sp, -16
	sw ra, 0(sp)
	sw s0, 4(sp)
	sw s1, 8(sp)
	sw s2, 12(sp)
	
	sub s0, a3, a0
	mv s1, a0
	li s2, 0
	
	.horizontal_loop:
		add a0, s1, s0
		jal draw_point
		addi s0, s0, -1
		
		bge s0, s2, .horizontal_loop
	
	lw ra, 0(sp)
	lw s0, 4(sp)
	lw s1, 8(sp)
	lw s2, 12(sp)
	addi sp, sp, 16	
	
	jr ra
	
	
	
# Function: draw_vertical_line
# Parameters:

#	a1: y coordinate
#	a2: color of the line
#	a3: ending y coordinate


# Return
#	void
draw_vertical_line:
	#a3 es la suma del length con pos y
	addi sp, sp, -16
	sw ra, 0(sp)
	sw s0, 4(sp)
	sw s1, 8(sp)
	sw s2, 12(sp)
	
	sub s0, a3, a1 #resto la ymax con la y0
	mv s1, a1 #cargo y0 en registro
	li s2, 0 #cargo 0 en registro s2
	
	.vertical_loop:
		add a1, s1, s0 # (ymax-y0)+y0
		jal draw_point
		addi s0, s0, -1 #le resto -1 (ymax-yo)
		
		bge s0, s2, .vertical_loop
	
	
	lw ra, 0(sp)
	lw s0, 4(sp)
	lw s1, 8(sp)
	lw s2, 12(sp)
	
	addi sp, sp, 16	
	
	jr ra
	
# Function: clear_board
# Parameters:
#	none
# Return
#	void
clear_board:
	lw t0, color_black
	li t1, TOTAL_PIXELS
	li t2, FOUR_BYTES
	
	.start_clear_loop:
		sub t1, t1, t2
		add t3, t1, gp
		sw t0, (t3)
		beqz t1, .end_clear_loop
		j .start_clear_loop
		
	.end_clear_loop:
	
	jr ra


draw_game_over:

	addi sp, sp, -4
	sw ra, 0(sp)
    	#Letra G
    	li a0, 8
    	li a1, 3

    	lw a2, color_white
    	li a3, 14
    	jal draw_vertical_line
    	
    	li a0, 9
    	jal draw_vertical_line
    	
    	li a0, 10
    	li a1, 3
    	li a3, 14
    	jal draw_horizontal_line
    	li a1, 4
     	jal draw_horizontal_line
     	li a1, 13
     	jal draw_horizontal_line
	li a1, 14
    	jal draw_horizontal_line
    	
    	li a0, 14
    	li a1, 9
    	li a3, 14
    	jal draw_vertical_line
    	
    	li a0, 11
    	li a1, 9
    	li a3, 13
    	jal draw_horizontal_line
    	li a1, 10
    	jal draw_horizontal_line
    	
    	#Letra A
    	li a0, 17
    	li a1, 7
    	li a3, 14
    	jal draw_vertical_line
    	li a0, 18
    	jal draw_vertical_line
    	li a0, 19
    	li a1, 3
    	li a3, 9
    	jal draw_vertical_line
    	li a0, 23
        jal draw_vertical_line
        li a0, 24
        li a1, 7
        li a3, 14
        jal draw_vertical_line
        li a0, 25
        jal draw_vertical_line
        
        li a0, 20 
        li a1, 3
        li a3, 22
        jal draw_horizontal_line
        li a1, 8
        jal draw_horizontal_line
        li a1, 9
        jal draw_horizontal_line
        
        li a0, 21
        li a1, 5
        lw a2, color_red
        jal draw_point
        

        
        
        #Letra M
        li a0, 28
        li a1, 3
        li a3, 14
        jal draw_vertical_line
        li a0, 29
        jal draw_vertical_line
        li a0, 30
        jal draw_vertical_line
        
        li a0, 39
        li a1, 3
        li a3, 14
        jal draw_vertical_line
        
        li a0, 40
        jal draw_vertical_line
        li a0, 41
        jal draw_vertical_line
        
        li a0, 34
        li a1, 7
        li a3, 9
        jal draw_vertical_line
        li a0, 35
        jal draw_vertical_line
        
        li a0, 31
        li a1, 4
        li a3, 5
        jal draw_vertical_line
       
        li a0, 32
        li a1, 5
        li a3, 6
        jal draw_vertical_line 
      
        li a0, 33
        li a1, 6
        li a3, 7
        jal draw_vertical_line
        
        li a0, 38
        li a1, 4
        li a3, 5
        jal draw_vertical_line
       
        li a0, 37
        li a1, 5
        li a3, 6
        jal draw_vertical_line 
      
        li a0, 36
        li a1, 6
        li a3, 7
        jal draw_vertical_line
        
        #Letra E
        
        li a0, 45
        li a1, 3
        li a3, 14
        jal draw_vertical_line

        li a0, 46
        li a1, 3
        li a3, 14
        jal draw_vertical_line
        
	li a0, 47
	li a1, 3
	li a3, 52
	jal draw_horizontal_line
	
	li a0, 47
	li a1, 4
	li a3, 52
	jal draw_horizontal_line
	
	li a0, 47
	li a1, 8
	li a3, 51
	jal draw_horizontal_line
	
	li a0, 47
	li a1, 9
	li a3, 51
	jal draw_horizontal_line
	
	li a0, 47
	li a1, 13
	li a3, 52
	jal draw_horizontal_line
	
	li a0, 47
	li a1, 14
	li a3, 52
	jal draw_horizontal_line
        lw a2, color_cyan
	#Letra O
	
	li a0, 12
	li a1, 18
	li a3, 30
	jal draw_vertical_line
	
	li a0, 13
	li a1, 18
	li a3, 30
	jal draw_vertical_line
	
	li a0, 17
	li a1, 18
	li a3, 30
	jal draw_vertical_line
	
	li a0, 18
	li a1, 18
	li a3, 30
	jal draw_vertical_line
	
	li a0, 13
	li a1, 18
	li a3, 16
	jal draw_horizontal_line
	
	li a0, 13
	li a1, 19
	li a3, 16
	jal draw_horizontal_line
	
	li a0, 13
	li a1, 29
	li a3, 16
	jal draw_horizontal_line

	li a0, 13
	li a1, 30
	li a3, 16
	jal draw_horizontal_line
	
	#Letra V
	
	li a0, 20
	li a1, 18
	li a3, 23
	jal draw_vertical_line
	
	li a0, 21
	li a1, 23
	li a3, 24
	jal draw_vertical_line
	
	li a0, 22
	li a1, 23
	li a3, 30
	jal draw_vertical_line
	
	li a0, 23
	li a1, 26
	li a3, 30
	jal draw_vertical_line
	
	li a0, 24
	li a1, 28
	li a3, 30
	jal draw_vertical_line
	
	li a0, 25
	li a1, 24
	li a3, 28
	jal draw_vertical_line
	
	li a0, 26
	li a1, 20
	li a3, 27
	jal draw_vertical_line
	
	li a0, 27
	li a1, 18
	li a3, 24
	jal draw_vertical_line
	
	lw a2, color_yellow
	#Letra E

	li a0, 30
	li a1, 18
	li a3, 30
	jal draw_vertical_line
	
	li a0, 31
	li a1, 18
	li a3, 37
	jal draw_horizontal_line
	
	li a0, 31
	li a1, 19
	li a3, 37
	jal draw_horizontal_line
	
	li a0, 31
	li a1, 24
	li a3, 36
	jal draw_horizontal_line
	
	li a0, 31
	li a1, 25
	li a3, 36
	jal draw_horizontal_line
	
	li a0, 31
	li a1, 29
	li a3, 37
	jal draw_horizontal_line

	li a0, 31
	li a1, 30
	li a3, 37
	jal draw_horizontal_line
	
	#Letra R
	
	li a0, 40
	li a1, 18
	li a3, 30
	jal draw_vertical_line
	
	li a0, 41
	li a1, 18
	li a3, 30
	jal draw_vertical_line
	
	li a0, 47
	li a1, 18
	li a3, 23
	jal draw_vertical_line
	
	li a0, 42
	li a1, 23
	li a3, 24
	jal draw_vertical_line
	
	li a0, 43
	li a1, 23
	li a3, 24
	jal draw_vertical_line
	
	li a0, 44
	li a1, 24
	li a3, 25
	jal draw_vertical_line
	
	li a0, 45
	li a1, 25
	li a3, 26
	jal draw_vertical_line
	
	li a0, 46
	li a1, 26
	li a3, 27
	jal draw_vertical_line
	
	li a0, 47
	li a1, 27
	li a3, 30
	jal draw_vertical_line
	
	li a0, 42
	li a1, 18
	li a3, 46
	jal draw_horizontal_line
	
	li a0, 42
	li a1, 23
	li a3, 46
	jal draw_horizontal_line
	
	#SkullCandy suli
	lw a2, color_rosa
	li a0, 52
	li a1, 23
	li a3, 27
	jal draw_vertical_line
	
	li a0, 62
	li a1, 23
	li a3, 27
	jal draw_vertical_line
	
	li a0, 53
	li a1, 20
	li a3, 22
	jal draw_vertical_line
	
	li a0, 61
	li a1, 20
	li a3, 22
	jal draw_vertical_line
	
	li a0, 54
	li a1, 19
	li a3, 55
	jal draw_horizontal_line
	
	li a0, 59
	li a1, 19
	li a3, 60
	jal draw_horizontal_line
	
	li a0, 56
	li a1, 18
	li a3, 58
	jal draw_horizontal_line
	
	li a0, 53
	li a1, 28
	li a3, 54
	jal draw_horizontal_line
	
	li a0, 60
	li a1, 28
	li a3, 61
	jal draw_horizontal_line
	
	li a0, 55
	li a1, 30
	li a3, 59
	jal draw_horizontal_line
	
	li a0, 54
	li a1, 25
	li a3, 56
	jal draw_horizontal_line
	
	li a0, 58
	li a1, 25
	li a3, 60
	jal draw_horizontal_line
	
	li a0, 54
	li a1, 24
	jal draw_point
	
	li a0, 55
	li a1, 23
	jal draw_point
	
	li a0, 56
	li a1, 24
	jal draw_point
	
	li a0, 58
	li a1, 24
	jal draw_point
	
	li a0, 59
	li a1, 23
	jal draw_point
	
	li a0, 60
	li a1, 24
	jal draw_point
	
	li a0, 57
	li a1, 27
	jal draw_point
	
	li a0, 55
	li a1, 29
	jal draw_point
	
	li a0, 57
	li a1, 29
	jal draw_point
	
	li a0, 59
	li a1, 29
	jal draw_point
	
	li a0, 55
	li a1, 24
	lw a2, color_white
	jal draw_point
	
	li a0, 59
	li a1, 24
	lw a2, color_white
	jal draw_point
	#Fuego nivel sabemas
	
	li a0, 54
	li a1, 15
	li a3, 18
	lw a2, color_orange
	jal draw_vertical_line
	
	li a0, 55
	li a1, 14
	li a3, 15
	jal draw_vertical_line
	
	li a0, 56
	li a1, 13
	li a3, 14
	jal draw_vertical_line
	
	li a0, 57
	li a1, 12
	li a3, 13
	jal draw_vertical_line
	
	li a0, 58
	li a1, 11
	li a3, 12
	jal draw_vertical_line
	
	li a0, 59
	li a1, 10
	li a3, 11
	jal draw_vertical_line
	
	li a0, 60
	li a1, 10
	jal draw_point
	
	li a0, 61
	li a1, 9
	li a3, 17
	jal draw_vertical_line
	
	li a0, 60
	li a1, 17
	li a3, 18
	jal draw_vertical_line
	
	li a0, 55
	li a1, 16
	lw a2, color_yellow
	li a3, 18
	jal draw_vertical_line
	
	li a0, 56
	li a1, 15
	li a3, 17
	jal draw_vertical_line
	
	li a0, 57
	li a1, 14
	li a3, 17
	jal draw_vertical_line
	
	li a0, 58
	li a1, 13
	li a3, 17
	jal draw_vertical_line
	
	li a0, 59
	li a1, 12
	li a3, 18
	jal draw_vertical_line
	
	li a0, 60
	li a1, 11
	li a3, 16
	jal draw_vertical_line
	
	
	#Coloring
	li a0, 57
	li a1, 19
	lw a2, color_dark_blue
	li a3, 26
	jal draw_vertical_line
	
	li a0, 61
	li a1, 23
	li a3, 27
	jal draw_vertical_line
	
	li a0, 60
	li a1, 20
	li a3, 23
	jal draw_vertical_line
	
	li a0, 60
	li a1, 26
	li a3, 27
	jal draw_vertical_line
	
	li a0, 59
	li a1, 26
	li a3, 28
	jal draw_vertical_line
	
	li a0, 58
	li a1, 26
	li a3, 29
	jal draw_vertical_line
	
	li a0, 56
	li a1, 26
	li a3, 29
	jal draw_vertical_line
	
	li a0, 55
	li a1, 26
	li a3, 28
	jal draw_vertical_line
	
	li a0, 54
	li a1, 26
	li a3, 27
	jal draw_vertical_line
	
	li a0, 53
	li a1, 23
	li a3, 27
	jal draw_vertical_line
	
	li a0, 57
	li a1, 28
	jal draw_point
	
	li a0, 54
	li a1, 20
	li a3, 23
	jal draw_vertical_line
	
	li a0, 55
	li a1, 20
	li a3, 22
	jal draw_vertical_line
	
	li a0, 56
	li a1, 19
	li a3, 23
	jal draw_vertical_line
	
	li a0, 58
	li a1, 19
	li a3, 23
	jal draw_vertical_line
	
	li a0, 59
	li a1, 20
	li a3, 22
	jal draw_vertical_line

	lw ra, 0(sp)
	addi sp, sp, 4
	jr ra
		
	



sw_sound:

	addi sp, sp, -4
	sw ra, 0(sp)
	
	li a7, 32
	li a0, 1920
	ecall
	li a7, 31
	li a0, 24
	li a1, 15248
	li a2, 92
	li a3, 112
	ecall
	li a0, 48
	li a1, 718
	li a2, 56
	li a3, 105
	ecall
	li a0, 60
	li a2, 57
	li a3, 89
	ecall
	li a7, 32
	li a0, 945
	ecall
	li a7, 31
	li a0, 67
	li a1, 1693
	li a2, 57
	li a3, 89
	ecall
	li a7, 32
	li a0, 23
	ecall
	li a7, 31
	li a0, 55
	li a1, 1670
	li a2, 56
	li a3, 105
	ecall
	li a7, 32
	li a0, 1425
	ecall
	li a7, 31
	li a0, 47
	li a1, 1400
	li a2, 61
	li a3, 68
	ecall
	li a7, 32
	li a0, 435
	ecall
	li a7, 31
	li a0, 53
	li a1, 113
	li a2, 56
	li a3, 117
	ecall
	li a7, 32
	li a0, 15
	ecall
	li a7, 31
	li a0, 65
	li a1, 153
	li a2, 57
	li a3, 117
	ecall
	li a7, 32
	li a0, 323
	ecall
	li a7, 31
	li a0, 52
	li a1, 125
	li a2, 56
	li a3, 109
	ecall
	li a7, 32
	li a0, 30
	ecall
	li a7, 31
	li a0, 64
	li a1, 118
	li a2, 57
	li a3, 102
	ecall
	li a7, 32
	li a0, 290
	ecall
	li a7, 31
	li a0, 50
	li a1, 130
	li a2, 56
	li a3, 105
	ecall
	li a7, 32
	li a0, 5
	ecall
	li a7, 31
	li a0, 62
	li a1, 118
	li a2, 57
	li a3, 102
	ecall
	li a7, 32
	li a0, 288
	ecall
	li a7, 31
	li a0, 48
	li a1, 500
	li a2, 48
	li a3, 52
	ecall
	li a7, 32
	li a0, 28
	ecall
	li a7, 31
	li a0, 60
	li a1, 925
	li a2, 56
	li a3, 113
	ecall
	li a7, 32
	li a0, 10
	ecall
	li a7, 31
	li a0, 72
	li a1, 830
	li a2, 57
	li a3, 102
	ecall
	li a7, 32
	li a0, 458
	ecall
	li a7, 31
	li a0, 50
	li a1, 518
	li a2, 48
	li a3, 57
	ecall
	li a7, 32
	li a0, 5
	ecall
	li a7, 31
	li a0, 45
	li a1, 1438
	li a2, 61
	li a3, 79
	ecall
	li a7, 32
	li a0, 475
	ecall
	li a7, 31
	li a0, 52
	li a1, 533
	li a2, 48
	li a3, 62
	ecall
	li a7, 32
	li a0, 15
	ecall
	li a7, 31
	li a0, 55
	li a1, 1850
	li a2, 56
	li a3, 105
	ecall
	li a7, 32
	li a0, 13
	ecall
	li a7, 31
	li a0, 67
	li a1, 1715
	li a2, 57
	li a3, 89
	ecall
	li a7, 32
	li a0, 470
	ecall
	li a7, 31
	li a0, 53
	li a1, 428
	li a2, 48
	li a3, 67
	ecall
	li a7, 32
	li a0, 448
	ecall
	li a7, 31
	li a0, 55
	li a1, 538
	li a2, 48
	li a3, 72
	ecall
	li a7, 32
	li a0, 40
	ecall
	li a7, 31
	li a0, 43
	li a1, 1873
	li a2, 61
	li a3, 87
	ecall
	li a7, 32
	li a0, 23
	ecall
	li a7, 31
	li a0, 41
	li a1, 58
	li a2, 48
	li a3, 72
	ecall
	li a7, 32
	li a0, 60
	ecall
	li a7, 31
	li a0, 43
	li a1, 58
	li a2, 48
	li a3, 20
	ecall
	li a7, 32
	li a0, 60
	ecall
	li a7, 31
	li a0, 45
	li a1, 58
	li a2, 48
	li a3, 22
	ecall
	li a7, 32
	li a0, 60
	ecall
	li a7, 31
	li a0, 47
	li a1, 58
	li a2, 48
	li a3, 23
	ecall
	li a7, 32
	li a0, 60
	ecall
	li a7, 31
	li a0, 48
	li a1, 58
	li a2, 48
	li a3, 24
	ecall
	li a7, 32
	li a0, 60
	ecall
	li a7, 31
	li a0, 50
	li a1, 58
	li a2, 48
	li a3, 26
	ecall
	li a7, 32
	li a0, 60
	ecall
	li a7, 31
	li a0, 52
	li a1, 58
	li a2, 48
	li a3, 27
	ecall
	li a7, 32
	li a0, 60
	ecall
	li a7, 31
	li a0, 53
	li a1, 58
	li a2, 48
	li a3, 29
	ecall
	li a7, 32
	li a0, 60
	ecall
	li a7, 31
	li a0, 55
	li a1, 58
	li a2, 48
	li a3, 30
	ecall
	li a7, 32
	li a0, 60
	ecall
	li a7, 31
	li a0, 57
	li a1, 58
	li a2, 48
	li a3, 32
	ecall
	li a7, 32
	li a0, 60
	ecall
	li a7, 31
	li a0, 59
	li a1, 58
	li a2, 48
	li a3, 33
	ecall
	li a7, 32
	li a0, 60
	ecall
	li a7, 31
	li a0, 60
	li a1, 58
	li a2, 48
	li a3, 35
	ecall
	li a7, 32
	li a0, 60
	ecall
	li a7, 31
	li a0, 62
	li a1, 58
	li a2, 48
	li a3, 36
	ecall
	li a7, 32
	li a0, 60
	ecall
	li a7, 31
	li a0, 64
	li a1, 58
	li a2, 48
	li a3, 38
	ecall
	li a7, 32
	li a0, 60
	ecall
	li a7, 31
	li a0, 65
	li a1, 58
	li a2, 48
	li a3, 39
	ecall
	li a7, 32
	li a0, 60
	ecall
	li a7, 31
	li a0, 67
	li a1, 58
	li a2, 48
	li a3, 40
	ecall
	li a7, 32
	li a0, 40
	ecall
	li a7, 31
	li a0, 77
	li a1, 170
	li a2, 61
	li a3, 117
	ecall
	li a0, 65
	li a1, 113
	li a2, 57
	ecall
	li a7, 32
	li a0, 3
	ecall
	li a7, 31
	li a0, 53
	li a1, 150
	li a2, 56
	li a3, 113
	ecall
	li a7, 32
	li a0, 18
	ecall
	li a7, 31
	li a0, 69
	li a1, 58
	li a2, 48
	li a3, 42
	ecall
	li a7, 32
	li a0, 60
	ecall
	li a7, 31
	li a0, 71
	li a1, 58
	li a2, 48
	li a3, 55
	ecall
	li a7, 32
	li a0, 60
	ecall
	li a7, 31
	li a0, 72
	li a1, 58
	li a2, 48
	li a3, 59
	ecall
	li a7, 32
	li a0, 60
	ecall
	li a7, 31
	li a0, 74
	li a1, 58
	li a2, 48
	li a3, 63
	ecall
	li a7, 32
	li a0, 60
	ecall
	li a7, 31
	li a0, 76
	li a1, 58
	li a2, 48
	li a3, 67
	ecall
	li a7, 32
	li a0, 58
	ecall
	li a7, 31
	li a0, 64
	li a1, 88
	li a2, 57
	li a3, 95
	ecall
	li a7, 32
	li a0, 3
	ecall
	li a7, 31
	li a0, 77
	li a1, 58
	li a2, 48
	li a3, 71
	ecall
	li a7, 32
	li a0, 3
	ecall
	li a7, 31
	li a0, 52
	li a1, 125
	li a2, 56
	li a3, 105
	ecall
	li a7, 32
	li a0, 10
	ecall
	li a7, 31
	li a0, 76
	li a1, 133
	li a2, 61
	li a3, 117
	ecall
	li a7, 32
	li a0, 48
	ecall
	li a7, 31
	li a0, 79
	li a1, 58
	li a2, 48
	li a3, 75
	ecall
	li a7, 32
	li a0, 60
	ecall
	li a7, 31
	li a0, 81
	li a1, 58
	li a2, 48
	li a3, 79
	ecall
	li a7, 32
	li a0, 60
	ecall
	li a7, 31
	li a0, 83
	li a1, 58
	li a2, 48
	li a3, 83
	ecall
	li a7, 32
	li a0, 60
	ecall
	li a7, 31
	li a0, 84
	li a1, 58
	li a2, 48
	li a3, 87
	ecall
	li a7, 32
	li a0, 60
	ecall
	li a7, 31
	li a0, 86
	li a1, 58
	li a2, 48
	li a3, 91
	ecall
	li a7, 32
	li a0, 8
	ecall
	li a7, 31
	li a0, 50
	li a1, 168
	li a2, 56
	li a3, 105
	ecall
	li a7, 32
	li a0, 10
	ecall
	li a7, 31
	li a0, 74
	li a1, 148
	li a2, 61
	li a3, 117
	ecall
	li a7, 32
	li a0, 8
	ecall
	li a7, 31
	li a0, 62
	li a1, 115
	li a2, 57
	li a3, 95
	ecall
	li a7, 32
	li a0, 35
	ecall
	li a7, 31
	li a0, 88
	li a1, 58
	li a2, 48
	li a3, 95
	ecall
	li a7, 32
	li a0, 60
	ecall
	li a7, 31
	li a0, 89
	li a1, 58
	li a2, 48
	li a3, 100
	ecall
	li a7, 32
	li a0, 60
	ecall
	li a7, 31
	li a0, 91
	li a1, 58
	li a2, 48
	li a3, 104
	ecall
	li a7, 32
	li a0, 60
	ecall
	li a7, 31
	li a0, 93
	li a1, 58
	li a2, 48
	li a3, 108
	ecall
	li a7, 32
	li a0, 60
	ecall
	li a7, 31
	li a0, 95
	li a1, 58
	li a2, 48
	li a3, 112
	ecall
	li a7, 32
	li a0, 23
	ecall
	li a7, 31
	li a0, 60
	li a1, 928
	li a2, 56
	li a3, 109
	ecall
	li a7, 32
	li a0, 15
	ecall
	li a7, 31
	li a0, 84
	li a1, 1013
	li a2, 61
	li a3, 117
	ecall
	li a7, 32
	li a0, 5
	ecall
	li a7, 31
	li a0, 48
	li a1, 453
	li a2, 57
	li a3, 81
	ecall
	li a7, 32
	li a0, 13
	ecall
	li a7, 31
	li a0, 72
	li a1, 840
	li a2, 57
	li a3, 95
	ecall
	li a7, 32
	li a0, 5
	ecall
	li a7, 31
	li a0, 57
	li a1, 1925
	li a2, 48
	li a3, 48
	ecall
	li a0, 84
	li a1, 2863
	li a3, 55
	ecall
	li a0, 96
	li a3, 85
	ecall
	li a7, 32
	li a0, 430
	ecall
	li a7, 31
	li a0, 50
	li a1, 490
	li a2, 57
	li a3, 69
	ecall
	li a7, 32
	li a0, 480
	ecall
	li a7, 31
	li a0, 52
	li a1, 445
	li a2, 57
	li a3, 69
	ecall
	li a7, 32
	li a0, 18
	ecall
	li a7, 31
	li a0, 55
	li a1, 1865
	li a2, 56
	li a3, 101
	ecall
	li a7, 32
	li a0, 10
	ecall
	li a7, 31
	li a0, 67
	li a1, 1773
	li a2, 57
	li a3, 117
	ecall
	li a7, 32
	li a0, 23
	ecall
	li a7, 31
	li a0, 79
	li a1, 1798
	li a2, 61
	li a3, 117
	ecall
	li a7, 32
	li a0, 428
	ecall
	li a7, 31
	li a0, 53
	li a1, 495
	li a2, 57
	li a3, 65
	ecall
	li a7, 32
	li a0, 500
	ecall
	li a7, 31
	li a0, 55
	li a1, 445
	li a2, 57
	li a3, 81
	ecall
	li a7, 32
	li a0, 5
	ecall
	li a7, 31
	li a0, 60
	li a1, 1033
	li a2, 48
	li a3, 45
	ecall
	li a7, 32
	li a0, 493
	ecall
	li a7, 31
	li a0, 57
	li a1, 403
	li a2, 57
	li a3, 69
	ecall
	li a7, 32
	li a0, 450
	ecall
	li a7, 31
	li a0, 59
	li a1, 440
	li a2, 57
	li a3, 73
	ecall
	li a7, 32
	li a0, 25
	ecall
	li a7, 31
	li a0, 53
	li a1, 163
	li a2, 56
	li a3, 113
	ecall
	li a7, 32
	li a0, 13
	ecall
	li a7, 31
	li a0, 83
	li a1, 513
	li a2, 48
	li a3, 47
	ecall
	li a0, 95
	li a3, 77
	ecall
	li a7, 32
	li a0, 8
	ecall
	li a7, 31
	li a0, 77
	li a1, 173
	li a2, 61
	li a3, 117
	ecall
	li a7, 32
	li a0, 3
	ecall
	li a7, 31
	li a0, 65
	li a1, 123
	li a2, 57
	li a3, 117
	ecall
	li a7, 32
	li a0, 25
	ecall
	li a7, 31
	li a0, 59
	li a1, 453
	li a2, 48
	li a3, 54
	ecall
	li a7, 32
	li a0, 300
	ecall
	li a7, 31
	li a0, 76
	li a1, 133
	li a2, 61
	li a3, 117
	ecall
	li a7, 32
	li a0, 3
	ecall
	li a7, 31
	li a0, 52
	li a1, 133
	li a2, 56
	li a3, 101
	ecall
	li a7, 32
	li a0, 5
	ecall
	li a7, 31
	li a0, 64
	li a1, 93
	li a2, 57
	li a3, 89
	ecall
	li a7, 32
	li a0, 100
	ecall
	li a7, 31
	li a0, 60
	li a1, 343
	li a2, 57
	li a3, 61
	ecall
	li a7, 32
	li a0, 20
	ecall
	li a7, 31
	li a0, 84
	li a1, 480
	li a2, 48
	li a3, 51
	ecall
	li a0, 96
	li a3, 81
	ecall
	li a7, 32
	li a0, 5
	ecall
	li a7, 31
	li a0, 60
	li a1, 495
	li a2, 48
	li a3, 56
	ecall
	li a7, 32
	li a0, 183
	ecall
	li a7, 31
	li a0, 74
	li a1, 155
	li a2, 61
	li a3, 117
	ecall
	li a7, 32
	li a0, 3
	ecall
	li a7, 31
	li a0, 50
	li a1, 205
	li a2, 56
	li a3, 105
	ecall
	li a7, 32
	li a0, 38
	ecall
	li a7, 31
	li a0, 62
	li a1, 98
	li a2, 57
	li a3, 89
	ecall
	li a7, 32
	li a0, 245
	ecall
	li a7, 31
	li a0, 60
	li a1, 493
	li a2, 57
	li a3, 73
	ecall
	li a7, 32
	li a0, 13
	ecall
	li a7, 31
	li a0, 79
	li a1, 3458
	li a2, 48
	li a3, 59
	ecall
	li a0, 91
	li a3, 89
	ecall
	li a7, 32
	li a0, 3
	ecall
	li a7, 31
	li a0, 57
	li a1, 1955
	li a2, 48
	li a3, 58
	ecall
	li a7, 32
	li a0, 8
	ecall
	li a7, 31
	li a0, 72
	li a1, 1903
	li a2, 57
	li a3, 95
	ecall
	li a7, 32
	li a0, 3
	ecall
	li a7, 31
	li a0, 84
	li a1, 1925
	li a2, 61
	li a3, 117
	ecall
	li a7, 32
	li a0, 30
	ecall
	li a7, 31
	li a0, 60
	li a1, 1883
	li a2, 56
	li a3, 113
	ecall
	li a7, 32
	li a0, 445
	ecall
	li a7, 31
	li a0, 62
	li a1, 415
	li a2, 57
	li a3, 65
	ecall
	li a7, 32
	li a0, 460
	ecall
	li a7, 31
	li a0, 64
	li a1, 433
	li a2, 57
	li a3, 85
	ecall
	li a7, 32
	li a0, 475
	ecall
	li a7, 31
	li a0, 65
	li a1, 440
	li a2, 57
	li a3, 69
	ecall
	li a7, 32
	li a0, 38
	ecall
	li a7, 31
	li a0, 30
	li a1, 145
	li a2, 127
	li a3, 106
	ecall
	li a7, 32
	li a0, 240
	ecall
	li a7, 31
	li a0, 30
	li a1, 83
	li a2, 127
	li a3, 106
	ecall
	li a7, 32
	li a0, 120
	ecall
	li a7, 31
	li a0, 30
	li a1, 128
	li a2, 127
	li a3, 106
	ecall
	li a7, 32
	li a0, 88
	ecall
	li a7, 31
	li a0, 67
	li a1, 408
	li a2, 57
	li a3, 81
	ecall
	li a7, 32
	li a0, 25
	ecall
	li a7, 31
	li a0, 55
	li a1, 1763
	li a2, 56
	li a3, 97
	ecall
	li a0, 79
	li a1, 1693
	li a2, 61
	li a3, 117
	ecall
	li a7, 32
	li a0, 8
	ecall
	li a7, 31
	li a0, 55
	li a1, 1783
	li a2, 48
	li a3, 65
	ecall
	li a7, 32
	li a0, 13
	ecall
	li a7, 31
	li a0, 67
	li a1, 1790
	li a2, 57
	li a3, 109
	ecall
	li a7, 32
	li a0, 108
	ecall
	li a7, 31
	li a0, 30
	li a1, 348
	li a2, 127
	li a3, 106
	ecall
	li a7, 32
	li a0, 310
	ecall
	li a7, 31
	li a0, 69
	li a1, 460
	li a2, 57
	li a3, 73
	ecall
	li a7, 32
	li a0, 50
	ecall
	li a7, 31
	li a0, 30
	li a1, 58
	li a2, 127
	li a3, 106
	ecall
	li a7, 32
	li a0, 60
	ecall
	li a7, 31
	li a0, 30
	li a1, 58
	li a2, 127
	li a3, 106
	ecall
	li a7, 32
	li a0, 60
	ecall
	li a7, 31
	li a0, 30
	li a1, 58
	li a2, 127
	li a3, 106
	ecall
	li a7, 32
	li a0, 60
	ecall
	li a7, 31
	li a0, 30
	li a1, 58
	li a2, 127
	li a3, 106
	ecall
	li a7, 32
	li a0, 180
	ecall
	li a7, 31
	li a0, 30
	li a1, 535
	li a2, 127
	li a3, 106
	ecall
	li a7, 32
	li a0, 80
	ecall
	li a7, 31
	li a0, 71
	li a1, 445
	li a2, 57
	li a3, 77
	ecall
	li a7, 32
	li a0, 13
	ecall
	li a7, 31
	li a0, 60
	li a1, 693
	li a2, 125
	li a3, 80
	ecall
	li a7, 32
	li a0, 480
	ecall
	li a7, 31
	li a0, 72
	li a1, 385
	li a2, 57
	li a3, 81
	ecall
	li a7, 32
	li a0, 415
	ecall
	li a7, 31
	li a0, 65
	li a1, 70
	li a2, 57
	li a3, 107
	ecall
	li a7, 32
	li a0, 3
	ecall
	li a7, 31
	li a0, 46
	li a1, 63
	li a2, 56
	li a3, 92
	ecall
	li a0, 62
	li a1, 83
	li a2, 61
	li a3, 90
	ecall
	li a7, 32
	li a0, 3
	ecall
	li a7, 31
	li a0, 77
	li a1, 68
	li a2, 61
	li a3, 109
	ecall
	li a7, 32
	li a0, 88
	ecall
	li a7, 31
	li a0, 31
	li a1, 3803
	li a2, 92
	li a3, 76
	ecall
	li a0, 43
	li a1, 2890
	li a2, 48
	li a3, 60
	ecall
	li a0, 86
	li a1, 3253
	li a3, 54
	ecall
	li a0, 98
	li a1, 3243
	li a3, 100
	ecall
	li a0, 65
	li a1, 1880
	li a2, 57
	li a3, 83
	ecall
	li a0, 36
	li a1, 13
	li a2, 32
	li a3, 72
	ecall
	li a0, 44
	li a3, 103
	ecall
	li a7, 32
	li a0, 3
	ecall
	li a7, 31
	li a0, 62
	li a1, 1875
	li a2, 61
	li a3, 90
	ecall
	li a0, 77
	li a1, 1843
	li a3, 122
	ecall
	li a7, 32
	li a0, 13
	ecall
	li a7, 31
	li a0, 46
	li a1, 1858
	li a2, 56
	li a3, 104
	ecall
	li a7, 32
	li a0, 105
	ecall
	li a7, 31
	li a0, 44
	li a1, 13
	li a2, 32
	li a3, 60
	ecall
	
	lw ra, 0(sp)
	addi sp, sp, -4
	jr ra





game_over_sound:
	addi sp, sp, -4
	sw ra, 0(sp)

	li a7, 32
	li a0, 0
	ecall
	li a7, 31
	li a0, 89
	li a1, 174
	li a2, 0
	li a3, 70
	ecall
	li a7, 32
	li a0, 116
	ecall
	li a7, 31
	li a0, 85
	li a1, 198
	li a2, 0
	li a3, 68
	ecall
	li a7, 32
	li a0, 116
	ecall
	li a7, 31
	li a0, 87
	li a1, 186
	li a2, 0
	li a3, 70
	ecall
	li a7, 32
	li a0, 105
	ecall
	li a7, 31
	li a0, 83
	li a1, 233
	li a2, 0
	li a3, 70
	ecall
	li a7, 32
	li a0, 12
	ecall
	li a7, 31
	li a0, 102
	li a1, 209
	li a2, 0
	li a3, 45
	ecall
	li a7, 32
	li a0, 105
	ecall
	li a7, 31
	li a0, 85
	li a1, 209
	li a2, 0
	li a3, 67
	ecall
	li a7, 32
	li a0, 128
	ecall
	li a7, 31
	li a0, 81
	li a1, 244
	li a2, 0
	li a3, 71
	ecall
	li a0, 100
	li a1, 233
	li a3, 45
	ecall
	li a7, 32
	li a0, 105
	ecall
	li a7, 31
	li a0, 83
	li a1, 233
	li a2, 0
	li a3, 71
	ecall
	li a7, 32
	li a0, 12
	ecall
	li a7, 31
	li a0, 102
	li a1, 209
	li a2, 0
	li a3, 45
	ecall
	li a7, 32
	li a0, 105
	ecall
	li a7, 31
	li a0, 79
	li a1, 267
	li a2, 0
	li a3, 69
	ecall
	li a7, 32
	li a0, 12
	ecall
	li a7, 31
	li a0, 98
	li a1, 256
	li a2, 0
	li a3, 45
	ecall
	li a7, 32
	li a0, 105
	ecall
	li a7, 31
	li a0, 81
	li a1, 256
	li a2, 0
	li a3, 71
	ecall
	li a7, 32
	li a0, 12
	ecall
	li a7, 31
	li a0, 100
	li a1, 233
	li a2, 0
	li a3, 44
	ecall
	li a7, 32
	li a0, 105
	ecall
	li a7, 31
	li a0, 77
	li a1, 302
	li a2, 0
	li a3, 69
	ecall
	li a7, 32
	li a0, 12
	ecall
	li a7, 31
	li a0, 96
	li a1, 279
	li a2, 0
	li a3, 46
	ecall
	li a7, 32
	li a0, 116
	ecall
	li a7, 31
	li a0, 73
	li a1, 360
	li a2, 0
	li a3, 70
	ecall
	li a0, 92
	li a1, 349
	li a3, 47
	ecall
	li a0, 101
	li a1, 337
	li a3, 34
	ecall
	li a7, 32
	li a0, 907
	ecall
	li a7, 31
	li a0, 66
	li a1, 209
	li a2, 0
	li a3, 77
	ecall
	li a7, 32
	li a0, 12
	ecall
	li a7, 31
	li a0, 85
	li a1, 163
	li a2, 0
	li a3, 15
	ecall
	
	lw ra, 0(sp)
	addi sp, sp, 4
	jr ra

intro_sound:
	addi sp, sp, -4
	sw ra, 0(sp)
	
	li a7, 32
	li a0, 0
	ecall
	li a7, 31
	li a0, 72
	li a1, 140
	li a2, 0
	li a3, 69
	ecall
	li a0, 75
	ecall
	li a7, 32
	li a0, 12
	ecall
	li a7, 31
	li a0, 91
	li a1, 116
	li a2, 0
	li a3, 43
	ecall
	li a0, 94
	li a3, 44
	ecall
	li a0, 100
	li a3, 33
	ecall
	li a7, 32
	li a0, 174
	ecall
	li a7, 31
	li a0, 72
	li a1, 151
	li a2, 0
	li a3, 69
	ecall
	li a0, 75
	ecall
	li a7, 32
	li a0, 12
	ecall
	li a7, 31
	li a0, 91
	li a1, 116
	li a2, 0
	li a3, 42
	ecall
	li a0, 94
	li a3, 44
	ecall
	li a0, 100
	li a3, 33
	ecall
	li a7, 32
	li a0, 174
	ecall
	li a7, 31
	li a0, 75
	li a1, 151
	li a2, 0
	li a3, 69
	ecall
	li a7, 32
	li a0, 12
	ecall
	li a7, 31
	li a0, 72
	li a1, 140
	li a2, 0
	li a3, 69
	ecall
	li a0, 91
	li a1, 128
	li a3, 43
	ecall
	li a0, 94
	li a3, 44
	ecall
	li a0, 100
	li a1, 116
	li a3, 34
	ecall
	li a7, 32
	li a0, 186
	ecall
	li a7, 31
	li a0, 70
	li a1, 140
	li a2, 0
	li a3, 66
	ecall
	li a0, 74
	li a3, 69
	ecall
	li a0, 89
	li a1, 128
	li a3, 43
	ecall
	li a0, 93
	ecall
	li a0, 102
	li a1, 116
	li a3, 33
	ecall
	li a7, 32
	li a0, 12
	ecall
	li a7, 31
	li a0, 98
	li a1, 105
	li a2, 0
	li a3, 33
	ecall
	li a7, 32
	li a0, 174
	ecall
	li a7, 31
	li a0, 67
	li a1, 140
	li a2, 0
	li a3, 69
	ecall
	li a0, 72
	li a3, 68
	ecall
	li a0, 91
	li a1, 128
	li a3, 41
	ecall
	li a7, 32
	li a0, 12
	ecall
	li a7, 31
	li a0, 86
	li a1, 116
	li a2, 0
	li a3, 44
	ecall
	li a0, 95
	li a1, 105
	li a3, 30
	ecall
	li a0, 100
	li a3, 34
	ecall
	li a0, 101
	li a3, 26
	ecall
	li a7, 32
	li a0, 174
	ecall
	li a7, 31
	li a0, 70
	li a1, 140
	li a2, 0
	li a3, 66
	ecall
	li a0, 74
	li a3, 69
	ecall
	li a0, 93
	li a1, 128
	li a3, 44
	ecall
	li a7, 32
	li a0, 12
	ecall
	li a7, 31
	li a0, 89
	li a1, 116
	li a2, 0
	li a3, 43
	ecall
	li a0, 98
	li a1, 105
	li a3, 31
	ecall
	li a0, 102
	li a3, 30
	ecall
	li a7, 32
	li a0, 174
	ecall
	li a7, 31
	li a0, 72
	li a1, 791
	li a2, 0
	li a3, 69
	ecall
	li a0, 75
	li a1, 779
	ecall
	li a0, 94
	li a1, 256
	li a3, 44
	ecall
	li a7, 32
	li a0, 12
	ecall
	li a7, 31
	li a0, 91
	li a1, 302
	li a2, 0
	li a3, 42
	ecall
	li a0, 100
	li a1, 221
	li a3, 34
	ecall
	li a7, 32
	li a0, 256
	ecall
	li a7, 31
	li a0, 94
	li a1, 93
	li a2, 0
	li a3, 11
	ecall
	li a7, 32
	li a0, 70
	ecall
	li a7, 31
	li a0, 91
	li a1, 81
	li a2, 0
	li a3, 10
	ecall
	li a7, 32
	li a0, 1535
	ecall
	li a7, 31
	li a0, 75
	li a1, 151
	li a2, 0
	li a3, 69
	ecall
	
	lw ra, 0(sp)
	addi sp, sp, -4
	jr ra

				
# Function: draw_title_screen
# Parameters:
#	none
# Return
#	void

	
draw_title_screen:

	addi sp, sp, -4
	sw ra, 0(sp)
	
	# BOMBERMAN text
	# The B
	li a0, PONG_TEXT_X
	li a1, PONG_TEXT_Y
	lw a2, color_white
	li a3, PONG_TEXT_Y
	addi a3, a3, PONG_TEXT_H
	jal draw_vertical_line
	
	li a0, PONG_TEXT_X
	addi a0, a0, 4
	li a1, PONG_TEXT_Y
	addi a1, a1, 1
	lw a2, color_white
	addi a3, a1, 1
	jal draw_vertical_line
	
	li a0, PONG_TEXT_X
	addi a0, a0, 4
	li a1, PONG_TEXT_Y
	addi a1, a1, 4
	lw a2, color_white
	addi a3, a1, 1
	jal draw_vertical_line
	
	li a0, PONG_TEXT_X
	addi a0, a0, 1
	li a1, PONG_TEXT_Y
	addi a1, a1, 3
	lw a2, color_white
	addi a3, a0, 2
	jal draw_horizontal_line
	
	li a0, PONG_TEXT_X
	addi a0, a0, 1
	li a1, PONG_TEXT_Y
	addi a1, a1, 5
	lw a2, color_white
	addi a3, a0, 2
	jal draw_horizontal_line
	
	li a0, PONG_TEXT_X
	addi a0, a0, 1
	li a1, PONG_TEXT_Y
	lw a2, color_white
	addi a3, a0, 3
	jal draw_horizontal_line
	
	# The O
	li a0, PONG_TEXT_X
	addi a0, a0, 6
	li a1, PONG_TEXT_Y
	lw a2, color_white
	li a3, PONG_TEXT_Y
	addi a3, a3, PONG_TEXT_H
	jal draw_vertical_line
	
	li a0, PONG_TEXT_X
	addi a0, a0, 10
	li a1, PONG_TEXT_Y
	lw a2, color_white
	li a3, PONG_TEXT_Y
	addi a3, a3, PONG_TEXT_H
	jal draw_vertical_line
	
	li a0, PONG_TEXT_X
	addi a0, a0, 6
	li a1, PONG_TEXT_Y
	lw a2, color_white
	addi a3, a0, 3
	jal draw_horizontal_line

	li a0, PONG_TEXT_X
	addi a0, a0, 6
	li a1, PONG_TEXT_Y
	addi a1,  a1, 5
	lw a2, color_white
	addi a3, a0, 3
	jal draw_horizontal_line
			
	# The M
	li a0, PONG_TEXT_X
	addi a0, a0, 12
	li a1, PONG_TEXT_Y
	lw a2, color_white
	li a3, PONG_TEXT_Y
	addi a3, a3, PONG_TEXT_H
	jal draw_vertical_line
	
	li a0, PONG_TEXT_X
	addi a0, a0, 13
	li a1, PONG_TEXT_Y
	lw a2, color_white
	addi a3, a1, 1
	jal draw_vertical_line
	
	li a0, PONG_TEXT_X
	addi a0, a0, 14
	li a1, PONG_TEXT_Y
	addi a1, a1, 2
	lw a2, color_white
	addi a3, a1, 1
	jal draw_vertical_line
		
	li a0, PONG_TEXT_X
	addi a0, a0, 15
	li a1, PONG_TEXT_Y
	addi a1, a1, 4
	lw a2, color_white
	addi a3, a1, 1
	jal draw_vertical_line
	
	li a0, PONG_TEXT_X
	addi a0, a0, 16
	li a1, PONG_TEXT_Y
	addi a1, a1, 2
	lw a2, color_white
	addi a3, a1, 1
	jal draw_vertical_line
	
	li a0, PONG_TEXT_X
	addi a0, a0, 17
	li a1, PONG_TEXT_Y
	lw a2, color_white
	addi a3, a1, 1
	jal draw_vertical_line

	li a0, PONG_TEXT_X
	addi a0, a0, 18
	li a1, PONG_TEXT_Y
	lw a2, color_white
	li a3, PONG_TEXT_Y
	addi a3, a3, PONG_TEXT_H
	jal draw_vertical_line
	
	
	# The B
	li a0, PONG_TEXT_X
	addi a0, a0, 24
	li a1, PONG_TEXT_Y
	addi a1, a1, 1
	lw a2, color_white
	addi a3, a1, 1
	jal draw_vertical_line
	
	li a0, PONG_TEXT_X
	addi a0, a0, 24
	li a1, PONG_TEXT_Y
	addi a1, a1, 4
	lw a2, color_white
	addi a3, a1, 1
	jal draw_vertical_line
	
	li a0, PONG_TEXT_X
	addi a0, a0, 20
	li a1, PONG_TEXT_Y
	addi a1, a1, 1
	lw a2, color_white
	addi a3, a1, 4
	jal draw_vertical_line
	
	li a0, PONG_TEXT_X
	addi a0, a0, 20
	li a1, PONG_TEXT_Y
	addi a1, a1, 3
	lw a2, color_white
	addi a3, a0, 3
	jal draw_horizontal_line
	
	li a0, PONG_TEXT_X
	addi a0, a0, 20
	li a1, PONG_TEXT_Y
	addi a1, a1, 5
	lw a2, color_white
	addi a3, a0, 3
	jal draw_horizontal_line
	
	li a0, PONG_TEXT_X
	addi a0, a0, 20
	li a1, PONG_TEXT_Y
	lw a2, color_white
	addi a3, a0, 4
	jal draw_horizontal_line
	
	#The E
	
	li a0, PONG_TEXT_X
	addi a0, a0, 26
	li a1, PONG_TEXT_Y
	addi a1, a1, 1
	lw a2, color_white
	addi a3, a1, 3
	jal draw_vertical_line
	
	li a0, PONG_TEXT_X
	addi a0, a0, 26
	li a1, PONG_TEXT_Y
	addi a1, a1, 3
	lw a2, color_white
	addi a3, a0, 3
	jal draw_horizontal_line
	
	li a0, PONG_TEXT_X
	addi a0, a0, 26
	li a1, PONG_TEXT_Y
	addi a1, a1, 5
	lw a2, color_white
	addi a3, a0, 3
	jal draw_horizontal_line
	
	li a0, PONG_TEXT_X
	addi a0, a0, 26
	li a1, PONG_TEXT_Y
	lw a2, color_white
	addi a3, a0, 3
	jal draw_horizontal_line
	
	#The R
	
	li a0, PONG_TEXT_X
	addi a0, a0, 31
	li a1, PONG_TEXT_Y
	addi a1, a1, 1
	lw a2, color_white
	addi a3, a1, 4
	jal draw_vertical_line
	
	li a0, PONG_TEXT_X
	addi a0, a0, 34
	li a1, PONG_TEXT_Y
	addi a1, a1, 1
	lw a2, color_white
	addi a3, a1, 1
	jal draw_vertical_line
	
	li a0, PONG_TEXT_X
	addi a0, a0, 34
	li a1, 8
	addi a1, a1, 1
	lw a2, color_white
	addi a3, a1, 1
	jal draw_vertical_line
	
	li a0, PONG_TEXT_X
	addi a0, a0, 31
	li a1, PONG_TEXT_Y
	addi a1, a1, 3
	lw a2, color_white
	addi a3, a0, 2
	jal draw_horizontal_line
	
	
	li a0, PONG_TEXT_X
	addi a0, a0, 31
	li a1, PONG_TEXT_Y
	lw a2, color_white
	addi a3, a0, 3
	jal draw_horizontal_line
	
	# The M
	
	li a0, PONG_TEXT_X
	addi a0, a0, 36
	li a1, PONG_TEXT_Y
	lw a2, color_white
	li a3, PONG_TEXT_Y
	addi a3, a3, PONG_TEXT_H
	jal draw_vertical_line
	
	li a0, PONG_TEXT_X
	addi a0, a0, 37
	li a1, PONG_TEXT_Y
	lw a2, color_white
	addi a3, a1, 1
	jal draw_vertical_line
	
	li a0, PONG_TEXT_X
	addi a0, a0, 38
	li a1, PONG_TEXT_Y
	addi a1, a1, 2
	lw a2, color_white
	addi a3, a1, 1
	jal draw_vertical_line
		
	li a0, PONG_TEXT_X
	addi a0, a0, 39
	li a1, PONG_TEXT_Y
	addi a1, a1, 4
	lw a2, color_white
	addi a3, a1, 1
	jal draw_vertical_line
	
	li a0, PONG_TEXT_X
	addi a0, a0, 40
	li a1, PONG_TEXT_Y
	addi a1, a1, 2
	lw a2, color_white
	addi a3, a1, 1
	jal draw_vertical_line
	
	li a0, PONG_TEXT_X
	addi a0, a0, 41
	li a1, PONG_TEXT_Y
	lw a2, color_white
	addi a3, a1, 1
	jal draw_vertical_line

	li a0, PONG_TEXT_X
	addi a0, a0, 42
	li a1, PONG_TEXT_Y
	lw a2, color_white
	li a3, PONG_TEXT_Y
	addi a3, a3, PONG_TEXT_H
	jal draw_vertical_line
	
			
	#The A
	li a0, PONG_TEXT_X
	addi a0, a0, 44
	li a1, PONG_TEXT_Y
	lw a2, color_white
	li a3, PONG_TEXT_Y
	addi a3, a3, PONG_TEXT_H
	jal draw_vertical_line
	
	li a0, PONG_TEXT_X
	addi a0, a0, 47
	li a1, PONG_TEXT_Y
	lw a2, color_white
	li a3, PONG_TEXT_Y
	addi a3, a3, PONG_TEXT_H
	jal draw_vertical_line
	
	li a0, PONG_TEXT_X
	addi a0, a0, 44
	li a1, PONG_TEXT_Y
	lw a2, color_white
	addi a3, a0, 2
	jal draw_horizontal_line
	
	li a0, PONG_TEXT_X
	addi a0, a0, 44
	li a1, 8
	lw a2, color_white
	addi a3, a0, 2
	jal draw_horizontal_line
	
	# The M
	
	li a0, PONG_TEXT_X
	addi a0, a0, 49
	li a1, PONG_TEXT_Y
	lw a2, color_white
	li a3, PONG_TEXT_Y
	addi a3, a3, PONG_TEXT_H
	jal draw_vertical_line
	
	li a0, PONG_TEXT_X
	addi a0, a0, 50
	li a1, PONG_TEXT_Y
	lw a2, color_white
	addi a3, a1, 1
	jal draw_vertical_line

	li a0, PONG_TEXT_X
	addi a0, a0, 51
	li a1, PONG_TEXT_Y
	addi a1, a1, 2
	lw a2, color_white
	addi a3, a1, 1
	jal draw_vertical_line
	
	li a0, PONG_TEXT_X
	addi a0, a0, 52
	li a1, PONG_TEXT_Y
	addi a1, a1, 4
	lw a2, color_white
	addi a3, a1, 1
	jal draw_vertical_line
	
	li a0, PONG_TEXT_X
	addi a0, a0, 53
	li a1, PONG_TEXT_Y
	lw a2, color_white
	li a3, PONG_TEXT_Y
	addi a3, a3, PONG_TEXT_H
	jal draw_vertical_line
	
#######################################################################################################	
	# The P
	
	li a0, PRESS_TEXT_X
	li a1, PRESS_TEXT_Y
	lw a2, color_white
	li a3, PRESS_TEXT_Y
	addi a3, a3, PRESS_TEXT_H
	jal draw_vertical_line
	
	li a0, PRESS_TEXT_X
	addi a0, a0, 3
	li a1, PRESS_TEXT_Y
	lw a2, color_white
	li a3, PRESS_TEXT_Y
	addi a3, a3, 2
	jal draw_vertical_line
	
	li a0, PRESS_TEXT_X
	li a1, PRESS_TEXT_Y
	lw a2, color_white
	addi a3, a0, 2
	jal draw_horizontal_line
	
	li a0, PRESS_TEXT_X
	li a1, PRESS_TEXT_Y
	addi a1, a1, 2
	lw a2, color_white
	addi a3, a0, 2
	jal draw_horizontal_line
	
	# The R
	
	li a0, PRESS_TEXT_X
	addi a0, a0, 5
	li a1, PRESS_TEXT_Y
	lw a2, color_white
	li a3, PRESS_TEXT_Y
	addi a3, a3, PRESS_TEXT_H
	jal draw_vertical_line
	
	li a0, PRESS_TEXT_X
	addi a0, a0, 8
	li a1, PRESS_TEXT_Y
	addi a1, a1, 3
	lw a2, color_white
	li a3, PRESS_TEXT_Y
	addi a3, a3, PRESS_TEXT_H
	jal draw_vertical_line
	
	li a0, PRESS_TEXT_X
	addi a0, a0, 5
	li a1, PRESS_TEXT_Y
	addi a1, a1, 2
	lw a2, color_white
	addi a3, a0, 2
	jal draw_horizontal_line
	
	li a0, PRESS_TEXT_X
	addi a0, a0, 5
	li a1, PRESS_TEXT_Y
	lw a2, color_white
	addi a3, a0, 3
	jal draw_horizontal_line
	
	li a0, PRESS_TEXT_X
	addi a0, a0, 8
	li a1, PRESS_TEXT_Y
	lw a2, color_white
	li a3, PRESS_TEXT_Y
	addi a3, a3, 1
	jal draw_vertical_line
	
	# The E 
	
	li a0, PRESS_TEXT_X
	addi a0, a0, 10
	li a1, PRESS_TEXT_Y
	lw a2, color_white
	li a3, PRESS_TEXT_Y
	addi a3, a3, PRESS_TEXT_H
	jal draw_vertical_line
	
	li a0, PRESS_TEXT_X
	addi a0, a0, 10
	li a1, PRESS_TEXT_Y
	lw a2, color_white
	addi a3, a0, 2
	jal draw_horizontal_line
	
	li a0, PRESS_TEXT_X
	addi a0, a0, 10
	li a1, PRESS_TEXT_Y
	addi a1, a1, 2
	lw a2, color_white
	addi a3, a0, 2
	jal draw_horizontal_line
	
	li a0, PRESS_TEXT_X
	addi a0, a0, 10
	li a1, PRESS_TEXT_Y
	addi a1, a1, 4
	lw a2, color_white
	addi a3, a0, 2
	jal draw_horizontal_line
	
	# The first S
	li a0, PRESS_TEXT_X
	addi a0, a0, 15
	li a1, PRESS_TEXT_Y
	lw a2, color_white
	addi a3, a1, PRESS_TEXT_H
	jal draw_vertical_line
	
	li a0, PRESS_TEXT_X
	addi a0, a0, 15
	li a1, PRESS_TEXT_Y
	addi a1, a1, 3
	lw a2, color_black
	jal draw_point
	
	li a0, PRESS_TEXT_X
	addi a0, a0, 16
	li a1, PRESS_TEXT_Y
	lw a2, color_white
	jal draw_point
	
	li a0, PRESS_TEXT_X
	addi a0, a0, 16
	li a1, PRESS_TEXT_Y
	addi a1,  a1, 2
	lw a2, color_white
	jal draw_point

	li a0, PRESS_TEXT_X
	addi a0, a0, 16
	li a1, PRESS_TEXT_Y
	addi a1,  a1, 4
	lw a2, color_white
	jal draw_point
	
	li a0, PRESS_TEXT_X
	addi a0, a0, 17
	li a1, PRESS_TEXT_Y
	lw a2, color_white
	addi a3, a1, PRESS_TEXT_H
	jal draw_vertical_line

	li a0, PRESS_TEXT_X
	addi a0, a0, 17
	li a1, PRESS_TEXT_Y
	addi a1,  a1, 1
	lw a2, color_black
	jal draw_point

	# The other S
		
	li a0, PRESS_TEXT_X
	addi a0, a0, 19
	li a1, PRESS_TEXT_Y
	lw a2, color_white
	addi a3, a1, PRESS_TEXT_H
	jal draw_vertical_line
	
	li a0, PRESS_TEXT_X
	addi a0, a0, 19
	li a1, PRESS_TEXT_Y
	addi a1, a1, 3
	lw a2, color_black
	jal draw_point
	
	li a0, PRESS_TEXT_X
	addi a0, a0, 20
	li a1, PRESS_TEXT_Y
	lw a2, color_white
	jal draw_point
	
	li a0, PRESS_TEXT_X
	addi a0, a0, 20
	li a1, PRESS_TEXT_Y
	addi a1,  a1, 2
	lw a2, color_white
	jal draw_point

	li a0, PRESS_TEXT_X
	addi a0, a0, 20
	li a1, PRESS_TEXT_Y
	addi a1,  a1, 4
	lw a2, color_white
	jal draw_point
	
	li a0, PRESS_TEXT_X
	addi a0, a0, 21
	li a1, PRESS_TEXT_Y
	lw a2, color_white
	addi a3, a1, PRESS_TEXT_H
	jal draw_vertical_line

	li a0, PRESS_TEXT_X
	addi a0, a0, 21
	li a1, PRESS_TEXT_Y
	addi a1,  a1, 1
	lw a2, color_black
	jal draw_point
	
	# The 1 

	li a0, PRESS_TEXT_X
	addi a0, a0, 26
	li a1, PRESS_TEXT_Y
	lw a2, color_white
	addi a3, a1, PRESS_TEXT_H
	jal draw_vertical_line
			
	li a0, PRESS_TEXT_X
	addi a0, a0, 25
	li a1, PRESS_TEXT_Y
	addi a1,  a1, 1
	lw a2, color_white
	jal draw_point
	
	li a0, PRESS_TEXT_X
	addi a0, a0, 25
	li a1, PRESS_TEXT_Y
	addi a1, a1, PRESS_TEXT_H
	lw a2, color_white
	addi a3, a0, 2
	jal draw_horizontal_line
	
	# Bomba
	
	li a0, PRESS_TEXT_X
	addi a0, a0, 30
	li a1, PRESS_TEXT_Y
	addi a1, a1, 3
	lw a2, color_white
	addi a3, a1, 0
	jal draw_vertical_line
	
	li a0, PRESS_TEXT_X
	addi a0, a0, 31
	li a1, PRESS_TEXT_Y
	addi a1, a1, 2
	lw a2, color_white
	addi a3, a1, 2
	jal draw_vertical_line
	
	li a0, PRESS_TEXT_X
	addi a0, a0, 32
	li a1, PRESS_TEXT_Y
	addi a1, a1, 1
	lw a2, color_white
	addi a3, a1, 4
	jal draw_vertical_line
	
	li a0, PRESS_TEXT_X
	addi a0, a0, 33
	li a1, PRESS_TEXT_Y
	lw a2, color_orange
	addi a3, a1, 0
	jal draw_vertical_line
	
	li a0, PRESS_TEXT_X
	addi a0, a0, 34
	li a1, PRESS_TEXT_Y
	lw a2, color_orange
	addi a3, a1, 0
	jal draw_vertical_line
	
	li a0, PRESS_TEXT_X
	addi a0, a0, 35
	li a1, PRESS_TEXT_Y
	addi a1, a1, 1
	lw a2, color_orange
	addi a3, a1, 0
	jal draw_vertical_line
	
	li a0, PRESS_TEXT_X
	addi a0, a0, 36
	li a1, PRESS_TEXT_Y
	addi a1, a1, 1
	lw a2, color_red
	addi a3, a1, 0
	jal draw_vertical_line
	
	li a0, PRESS_TEXT_X
	addi a0, a0, 33
	li a1, PRESS_TEXT_Y
	addi a1, a1, 2
	lw a2, color_white
	addi a3, a1, 2
	jal draw_vertical_line
	
	li a0, PRESS_TEXT_X
	addi a0, a0, 34
	li a1, PRESS_TEXT_Y
	addi a1, a1, 3
	lw a2, color_white
	addi a3, a1, 0
	jal draw_vertical_line
	
	#li a0, PRESS_TEXT_X
	#addi a0, a0, 25
	#li a1, PRESS_TEXT_Y
	#addi a1, a1, PRESS_TEXT_H
	#addi a3, a0, 2
	#jal draw_horizontal_line
					
	# The name																																																																
																																																																																																																													
	#The J
	li a0, NAME_TEXT_X
	li a1, NAME_TEXT_Y
	addi a0, a0, 2
	lw a2, color_white
	li a3, NAME_TEXT_Y
	addi a3, a1, PRESS_TEXT_H
	jal draw_vertical_line
	
	li a0, NAME_TEXT_X
	li a1, NAME_TEXT_Y
	lw a2, color_white
	addi a3, a0, 4
	jal draw_horizontal_line
	
	li a0, NAME_TEXT_X																																																																																																																																																																																						
	li a1, NAME_TEXT_Y
	addi a1, a1, 4
	lw a2, color_white
	addi a3, a0, 2
	jal draw_horizontal_line																																																																																																																																																																																						
				
	# The O
	
	li a0, NAME_TEXT_X
	addi a0, a0, 6
	li a1, NAME_TEXT_Y
	lw a2, color_white
	addi a3, a1, PRESS_TEXT_H
	jal draw_vertical_line
	
	li a0, NAME_TEXT_X
	addi a0, a0, 6																																																																																																																																																																																						
	li a1, NAME_TEXT_Y
	lw a2, color_white
	addi a3, a0, 3
	jal draw_horizontal_line
	
	li a0, NAME_TEXT_X
	addi a0, a0, 6																																																																																																																																																																																						
	li a1, NAME_TEXT_Y
	addi a1, a1, 4
	lw a2, color_white
	addi a3, a0, 3
	jal draw_horizontal_line
	
	li a0, NAME_TEXT_X
	addi a0, a0, 10
	li a1, NAME_TEXT_Y
	lw a2, color_white
	addi a3, a1, PRESS_TEXT_H
	jal draw_vertical_line
	
	#The first R
	li a0, NAME_TEXT_X
	addi a0, a0, 12
	li a1, NAME_TEXT_Y
	lw a2, color_white
	addi a3, a1, PRESS_TEXT_H
	jal draw_vertical_line
	
	li a0, NAME_TEXT_X
	addi a0, a0, 13																																																																																																																																																																																						
	li a1, NAME_TEXT_Y
	lw a2, color_white
	addi a3, a0, 2
	jal draw_horizontal_line
	
	li a0, NAME_TEXT_X
	addi a0, a0, 15
	li a1, NAME_TEXT_Y
	lw a2, color_white
	addi a3, a1, 1
	jal draw_vertical_line
	
	li a0, NAME_TEXT_X
	addi a0, a0, 12																																																																																																																																																																																						
	li a1, NAME_TEXT_Y
	addi a1, a1, 2
	lw a2, color_white
	addi a3, a0, 2
	jal draw_horizontal_line
	
	li a0, NAME_TEXT_X
	addi a0, a0, 15
	li a1, NAME_TEXT_Y
	addi a1, a1, 3
	lw a2, color_white
	addi a3, a1, 1
	jal draw_vertical_line
		
	
	# The D
	li a0, NAME_TEXT_X
	addi a0, a0, 17
	li a1, NAME_TEXT_Y
	lw a2, color_white
	addi a3, a1, PRESS_TEXT_H
	jal draw_vertical_line	
	
	li a0, NAME_TEXT_X
	addi a0, a0, 17																																																																																																																																																																																						
	li a1, NAME_TEXT_Y
	lw a2, color_white
	addi a3, a0, 1
	jal draw_horizontal_line
	
	li a0, NAME_TEXT_X
	addi a0, a0, 17																																																																																																																																																																																						
	li a1, NAME_TEXT_Y
	addi a1, a1, 4
	lw a2, color_white
	addi a3, a0, 1
	jal draw_horizontal_line
	
	li a0, NAME_TEXT_X
	addi a0, a0, 19
	li a1, NAME_TEXT_Y
	addi a1, a1, 1
	lw a2, color_white
	addi a3, a1, 2
	jal draw_vertical_line	
	
	# The I
	
	li a0, NAME_TEXT_X
	addi a0, a0, 22
	li a1, NAME_TEXT_Y
	lw a2, color_white
	addi a3, a1, PRESS_TEXT_H
	jal draw_vertical_line
	
	li a0, NAME_TEXT_X
	addi a0, a0, 21																																																																																																																																																																																						
	li a1, NAME_TEXT_Y
	lw a2, color_white
	addi a3, a0, 2
	jal draw_horizontal_line
	
	li a0, NAME_TEXT_X
	addi a0, a0, 21																																																																																																																																																																																						
	li a1, NAME_TEXT_Y
	addi a1, a1 , 4
	lw a2, color_white
	addi a3, a0, 2
	jal draw_horizontal_line
	
	##
	
	li a0, NAME_TEXT_X
	addi a0, a0, 25																																																																																																																																																																																						
	li a1, NAME_TEXT_Y
	addi a1, a1 , 2
	lw a2, color_white
	addi a3, a0, 2
	jal draw_horizontal_line
	
	## Parte de Maickol
		
	# M
	li a0, NAME_TEXT_X
	addi a0, a0, 29
	li a1, NAME_TEXT_Y
	lw a2, color_white
	li a3, NAME_TEXT_Y
	addi a3, a3, NAME_TEXT_H
	jal draw_vertical_line
	
	li a0, NAME_TEXT_X
	addi a0, a0, 30
	li a1, NAME_TEXT_Y
	lw a2, color_white
	addi a3, a1, 1
	jal draw_vertical_line

	li a0, NAME_TEXT_X
	addi a0, a0, 31
	li a1, NAME_TEXT_Y
	addi a1, a1, 2
	lw a2, color_white
	addi a3, a1, 1
	jal draw_vertical_line
	
	li a0, NAME_TEXT_X
	addi a0, a0, 32
	li a1, NAME_TEXT_Y
	addi a1, a1, 4
	lw a2, color_white
	addi a3, a1, 0
	jal draw_vertical_line
	
	li a0, NAME_TEXT_X
	addi a0, a0, 33
	li a1, NAME_TEXT_Y
	addi a1, a1, 2
	lw a2, color_white
	addi a3, a1, 1
	jal draw_vertical_line
	
	li a0, NAME_TEXT_X
	addi a0, a0, 34
	li a1, NAME_TEXT_Y
	lw a2, color_white
	addi a3, a1, 1
	jal draw_vertical_line
	
	li a0, NAME_TEXT_X
	addi a0, a0, 35
	li a1, NAME_TEXT_Y
	lw a2, color_white
	li a3, NAME_TEXT_Y
	addi a3, a3, NAME_TEXT_H
	jal draw_vertical_line
	
	# The A
	li a0, NAME_TEXT_X
	addi a0, a0, 37
	li a1, NAME_TEXT_Y
	lw a2, color_white
	li a3, NAME_TEXT_Y
	addi a3, a3, NAME_TEXT_H
	jal draw_vertical_line
	
	li a0, NAME_TEXT_X
	addi a0, a0, 39
	li a1, NAME_TEXT_Y
	lw a2, color_white
	li a3, NAME_TEXT_Y
	addi a3, a3, NAME_TEXT_H
	jal draw_vertical_line
	
	li a0, NAME_TEXT_X
	addi a0, a0, 37																																																																																																																																																																																						
	li a1, NAME_TEXT_Y
	addi a1, a1 , 2
	lw a2, color_white
	addi a3, a0, 2
	jal draw_horizontal_line
	
	li a0, NAME_TEXT_X
	addi a0, a0, 37																																																																																																																																																																																						
	li a1, NAME_TEXT_Y
	lw a2, color_white
	addi a3, a0, 2
	jal draw_horizontal_line
	
	# The I
	
	li a0, NAME_TEXT_X
	addi a0, a0, 42
	li a1, NAME_TEXT_Y
	lw a2, color_white
	addi a3, a1, PRESS_TEXT_H
	jal draw_vertical_line
	
	li a0, NAME_TEXT_X
	addi a0, a0, 41																																																																																																																																																																																						
	li a1, NAME_TEXT_Y
	lw a2, color_white
	addi a3, a0, 2
	jal draw_horizontal_line
	
	li a0, NAME_TEXT_X
	addi a0, a0, 41																																																																																																																																																																																						
	li a1, NAME_TEXT_Y
	addi a1, a1 , 4
	lw a2, color_white
	addi a3, a0, 2
	jal draw_horizontal_line
		
	# The C	
	
	li a0, NAME_TEXT_X
	addi a0, a0, 45
	li a1, NAME_TEXT_Y
	lw a2, color_white
	addi a3, a1, PRESS_TEXT_H
	jal draw_vertical_line
	
	li a0, NAME_TEXT_X
	addi a0, a0, 45																																																																																																																																																																																						
	li a1, NAME_TEXT_Y
	lw a2, color_white
	addi a3, a0, 2
	jal draw_horizontal_line
	
	li a0, NAME_TEXT_X
	addi a0, a0, 45																																																																																																																																																																																						
	li a1, NAME_TEXT_Y
	addi a1, a1 , 4
	lw a2, color_white
	addi a3, a0, 2
	jal draw_horizontal_line			
	
	# The K
	li a0, NAME_TEXT_X
	addi a0, a0, 49
	li a1, NAME_TEXT_Y
	lw a2, color_white
	addi a3, a1, PRESS_TEXT_H
	jal draw_vertical_line
	
	li a0, NAME_TEXT_X
	addi a0, a0, 50
	li a1, NAME_TEXT_Y
	addi a1, a1, 2
	lw a2, color_white
	addi a3, a1, 0
	jal draw_vertical_line
	
	li a0, NAME_TEXT_X
	addi a0, a0, 51
	li a1, NAME_TEXT_Y
	addi a1, a1, 1
	lw a2, color_white
	addi a3, a1, 0
	jal draw_vertical_line
	
	li a0, NAME_TEXT_X
	addi a0, a0, 51
	li a1, NAME_TEXT_Y
	addi a1, a1, 3
	lw a2, color_white
	addi a3, a1, 0
	jal draw_vertical_line
	
	li a0, NAME_TEXT_X
	addi a0, a0, 52
	li a1, NAME_TEXT_Y
	lw a2, color_white
	addi a3, a1, 0
	jal draw_vertical_line
	
	li a0, NAME_TEXT_X
	addi a0, a0, 52
	li a1, NAME_TEXT_Y
	addi a1, a1, 4
	lw a2, color_white
	addi a3, a1, 0
	jal draw_vertical_line
	
	# The O
	
	li a0, NAME_TEXT_X
	addi a0, a0, 54
	li a1, NAME_TEXT_Y
	lw a2, color_white
	addi a3, a1, PRESS_TEXT_H
	jal draw_vertical_line
	
	li a0, NAME_TEXT_X
	addi a0, a0, 57
	li a1, NAME_TEXT_Y
	lw a2, color_white
	addi a3, a1, PRESS_TEXT_H
	jal draw_vertical_line
	
	li a0, NAME_TEXT_X
	addi a0, a0, 54																																																																																																																																																																																						
	li a1, NAME_TEXT_Y
	addi a1, a1 , 4
	lw a2, color_white
	addi a3, a0, 2
	jal draw_horizontal_line
	
	li a0, NAME_TEXT_X
	addi a0, a0, 54																																																																																																																																																																																						
	li a1, NAME_TEXT_Y
	lw a2, color_white
	addi a3, a0, 2
	jal draw_horizontal_line			
						
	# The L			
	
	li a0, NAME_TEXT_X
	addi a0, a0, 59
	li a1, NAME_TEXT_Y
	lw a2, color_white
	addi a3, a1, PRESS_TEXT_H
	jal draw_vertical_line	
	
	li a0, NAME_TEXT_X
	addi a0, a0, 59																																																																																																																																																																																						
	li a1, NAME_TEXT_Y
	addi a1, a1 , 4
	lw a2, color_white
	addi a3, a0, 2
	jal draw_horizontal_line		
								
#####################################																						
																										
	lw ra, 0(sp)
	addi sp, sp, 4
	jr ra


# Function: clear_key_press
# Parameters:
# 	none.
# Return:
#	void.
clear_key_press:
	sw zero, KEY_INPUT_ADDRESS, t0
	jr ra
	
# Function: clear_key_status
# Parameters:
# 	none.
# Return:
#	void.
clear_key_status:
	sw zero, KEY_STATUS_ADDRESS, t0
	jr ra


end:

j end
