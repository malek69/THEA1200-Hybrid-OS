; ============================================================================
; quake_aura3d.s - Quake E1M1 "Slipgate Complex" na silniku Aura3D AGA v2.1.0
; ============================================================================
; Platforma: Commodore Amiga 1200 (MC68020+) / THEA1200 / FS-UAE / WinUAE
; Tryb video: 640x480 AGA 256 kolorów (MULTISCAN non-interlaced / fallback PAL LACE)
; Silnik 3D: Aura3D AGA v2.1.0 (ten sam rdzeń co w Astral Frontier: Solaris)
;   - draw_uv_z_tri (rasteryzer skanlinii UV + 16-bit Z-buffer)
;   - c2p_640x480_to_aga (Kalms 32-bit chunky->planar)
;   - fast_clear.i (czyszczenie bufora chunky i Z-bufora)
;   - gfx_engine.i (bare-metal AGA HAL, podwójne buforowanie, paleta 24-bit)
;   - thea1200_hw.i (pad CD32 THEA1200, mysz, CIA-A)
;   - 100% JIT-safe: brak zapisywalnych zmiennych w section code, zero FPU/040
;
; Sterowanie FPS:
;   W / Strzałka Góra / D-Pad Góra   : ruch do przodu
;   S / Strzałka Dół  / D-Pad Dół    : ruch do tyłu
;   A / D                            : strafe (krok w lewo / prawo)
;   Strzałka L/P / D-Pad L/P / Mysz  : obrót (yaw)
;   Spacja / LPM / Pad A (Czerwony)  : strzał (błysk + odrzut + licznik amunicji)
;   Tab / J / Pad B (Niebieski)      : skok
;   Esc / Q                          : wyjście do Workbencha
; ============================================================================

        machine 68020
        section code,code

Z_NEAR_CLIP     equ 48                  ; minimalna głębokość przycinania w kamerze
FOV_SCALE       equ 320                 ; skala rzutowania perspektywicznego (640x416)
SCREEN_CX       equ 320
SCREEN_CY       equ 208
VIEW_MAX_Y      equ 415                 ; okno 3D: Y = 0..415, HUD: Y = 416..479
PLAYER_EYE_Y    equ 0
MOVE_SPEED      equ 14
STRAFE_SPEED    equ 12
TURN_SPEED      equ 4

; Offsety w nagłówku q_level.bin ('QBSP' + 8 słów)
QL_HDR_SZ       equ 20
QL_NVERTS       equ 4
QL_NTRIS        equ 6
QL_NTEX         equ 8
QL_NCOLL        equ 10
QL_SPAWN_X      equ 12
QL_SPAWN_Y      equ 14
QL_SPAWN_Z      equ 16

; ============================================================================
; Punkt wejścia programu
; ============================================================================
start:
        movem.l d0-a6,-(sp)

        ; Inicjalizacja pozycji gracza z nagłówka poziomu
        lea     q_level_data,a0
        move.w  QL_SPAWN_X(a0),d0
        ext.l   d0
        lsl.l   #8,d0                   ; stałoprzecinkowe 24.8
        move.l  d0,pl_x
        move.w  QL_SPAWN_Y(a0),d0
        ext.l   d0
        lsl.l   #8,d0
        move.l  d0,pl_y
        move.w  QL_SPAWN_Z(a0),d0
        ext.l   d0
        lsl.l   #8,d0
        move.l  d0,pl_z
        clr.w   pl_yaw
        clr.w   pl_vy
        clr.b   pl_grounded
        move.b  #1,pl_grounded
        move.w  #100,pl_health
        move.w  #50,pl_armor
        move.w  #48,pl_ammo
        clr.w   gun_flash
        clr.w   gun_recoil
        clr.w   gun_bob_phase
        clr.l   frame_cnt
        clr.b   quit_flag
        clr.b   key_fwd
        clr.b   key_back
        clr.b   key_left
        clr.b   key_right
        clr.b   key_sl
        clr.b   key_sr
        clr.b   key_fire
        clr.b   key_jump
        move.b  #$ff,kbd_last_raw

        ; Przejęcie sprzętu AGA 640x480 przez Aura3D HAL
        jsr     sys_takeover
        tst.l   d0
        beq.w   exit_program

        ; Inicjalizacja pada CD32 / THEA1200 i myszy
        jsr     thea1200_init_hw

        ; Załaduj paletę Quake'a (256 x 3 B -> AGA 24-bit)
        lea     q_pal256_data,a0
        jsr     load_aga_256_palette

        ; Ustaw okno renderowania 3D: Y = 0..415 (HUD na dole Y = 416..479)
        move.w  #0,a3d_clip_ymin
        move.w  #VIEW_MAX_Y,a3d_clip_ymax
        move.w  #32767,a3d_flat_dist
        move.w  #32767,a3d_2x2_dist
        clr.w   v2_uv_anim_u
        clr.w   v2_uv_anim_v

        ; Wyczyść cały bufor chunky przed pierwszą klatką (aby tło HUD-a było czyste)
        jsr     clear_chunky

; ============================================================================
; Główna pętla klatki 3D
; ============================================================================
mainloop:
        jsr     wait_vbl
        bsr.w   poll_controls
        tst.b   quit_flag
        bne.w   exit_cleanup

        bsr.w   update_player
        bsr.w   clear_viewport_and_zbuf
        bsr.w   render_quake_world
        bsr.w   draw_weapon_and_crosshair
        bsr.w   draw_quake_hud

        ; Konwersja bufora chunky 640x480 -> 8 bitplanów AGA (Kalms C2P)
        jsr     c2p_640x480_to_aga
        addq.l  #1,frame_cnt
        bra.w   mainloop

exit_cleanup:
        jsr     sys_restore
exit_program:
        movem.l (sp)+,d0-a6
        moveq   #0,d0
        rts

; ============================================================================
; Stuby wymagane przez gfx_engine.i (brak modułu audio w tej wersji)
; ============================================================================
pt_music:
paula14_mix_frame:
vbl_poll_kbd_lmb:
        rts

; ============================================================================
; Odczyt klawiatury CIA-A, joysticka/pada CD32 i myszy THEA1200
; ============================================================================
poll_controls:
        movem.l d0-d3,-(sp)
        jsr     thea1200_read_peripherals

        ; Zresetuj chwilowe flagi jednorazowe
        clr.b   key_jump

        ; Odczyt wszystkich zaległych skankodów z CIA-A (bez blokowania)
        move.b  $bfec01,d0
        cmp.b   kbd_last_raw,d0
        beq.w   .chk_joy
        move.b  d0,kbd_last_raw

        ; ACK dla kontrolera klawiatury Amigi (~85 us)
        or.b    #$40,$bfee01
        move.b  $dff006,d1
.ack1:  cmp.b   $dff006,d1
        beq.s   .ack1
        move.b  $dff006,d1
.ack2:  cmp.b   $dff006,d1
        beq.s   .ack2
        and.b   #$bf,$bfee01

        ; Dekodowanie skankodu Amigi: bit 0 po NOT = 1 dla key-up
        not.b   d0
        lsr.b   #1,d0
        scs     d2                      ; d2 = $ff jeśli puszczony, $00 jeśli wciśnięty
        not.b   d2                      ; d2 = $ff jeśli wciśnięty, $00 jeśli puszczony
        and.w   #$7f,d0

        cmp.b   #$45,d0                 ; ESC = wyjście
        bne.s   .n_esc
        tst.b   d2
        beq.w   .chk_joy
        st      quit_flag
        bra.w   .pc_done
.n_esc: cmp.b   #$10,d0                 ; Q = wyjście
        bne.s   .n_q
        tst.b   d2
        beq.w   .chk_joy
        st      quit_flag
        bra.w   .pc_done
.n_q:   cmp.b   #$11,d0                 ; W
        beq.s   .set_fwd
        cmp.b   #$4c,d0                 ; Strzałka Góra
        bne.s   .n_fwd
.set_fwd:
        move.b  d2,key_fwd
        bra.s   .chk_joy
.n_fwd: cmp.b   #$21,d0                 ; S
        beq.s   .set_back
        cmp.b   #$4d,d0                 ; Strzałka Dół
        bne.s   .n_back
.set_back:
        move.b  d2,key_back
        bra.s   .chk_joy
.n_back:
        cmp.b   #$20,d0                 ; A = strafe w lewo
        bne.s   .n_sl
        move.b  d2,key_sl
        bra.s   .chk_joy
.n_sl:  cmp.b   #$22,d0                 ; D = strafe w prawo
        bne.s   .n_sr
        move.b  d2,key_sr
        bra.s   .chk_joy
.n_sr:  cmp.b   #$4f,d0                 ; Strzałka Lewo = obrót w lewo
        bne.s   .n_tl
        move.b  d2,key_left
        bra.s   .chk_joy
.n_tl:  cmp.b   #$4e,d0                 ; Strzałka Prawo = obrót w prawo
        bne.s   .n_tr
        move.b  d2,key_right
        bra.s   .chk_joy
.n_tr:  cmp.b   #$40,d0                 ; Spacja = strzał
        bne.s   .n_sp
        move.b  d2,key_fire
        bra.s   .chk_joy
.n_sp:  cmp.b   #$42,d0                 ; Tab = skok
        beq.s   .set_jmp
        cmp.b   #$26,d0                 ; J = skok
        bne.s   .chk_joy
.set_jmp:
        tst.b   d2
        beq.s   .chk_joy
        st      key_jump

.chk_joy:
        ; Joystick / D-Pad w Porcie 2 ($DFF00C)
        move.w  $dff00c,d0
        move.w  d0,d1
        lsr.w   #1,d1
        eor.w   d0,d1
        clr.b   joy_fwd
        clr.b   joy_back
        clr.b   joy_left
        clr.b   joy_right
        btst    #8,d1
        beq.s   .jn1
        st      joy_fwd
.jn1:   btst    #0,d1
        beq.s   .jn2
        st      joy_back
.jn2:   btst    #9,d0
        beq.s   .jn3
        st      joy_left
.jn3:   btst    #1,d0
        beq.s   .jn4
        st      joy_right
.jn4:
        ; Przyciski: LPM ($BFE001 bit 6), Joy Fire ($BFE001 bit 7), CD32 pad
        clr.b   joy_fire
        btst    #6,$bfe001
        bne.s   .n_lmb
        st      joy_fire
.n_lmb: btst    #7,$bfe001
        bne.s   .n_jfire
        st      joy_fire
.n_jfire:
        move.l  cd32_pad_buttons,d0
        btst    #CD32B_RED,d0
        beq.s   .n_pad_a
        st      joy_fire
.n_pad_a:
        btst    #CD32B_BLUE,d0
        beq.s   .n_pad_b
        st      key_jump
.n_pad_b:
        ; Obrót myszą (jeśli aktywna)
        move.w  mouse_dx,d0
        beq.s   .pc_done
        asr.w   #1,d0
        add.w   d0,pl_yaw
        and.w   #255,pl_yaw
.pc_done:
        movem.l (sp)+,d0-d3
        rts

; ============================================================================
; Fizyka gracza, ruch FPS, strafe, kolizje AABB, skok i animacja broni
; ============================================================================
update_player:
        movem.l d0-d7/a0,-(sp)

        ; Obrót (yaw: 0..255)
        move.b  key_left,d0
        or.b    joy_left,d0
        beq.s   .no_tl
        subq.w  #TURN_SPEED,pl_yaw
.no_tl: move.b  key_right,d0
        or.b    joy_right,d0
        beq.s   .no_tr
        addq.w  #TURN_SPEED,pl_yaw
.no_tr: and.w   #255,pl_yaw

        ; Oblicz sin(yaw) i cos(yaw) w skali -256..+256
        lea     sin_tab,a0
        move.w  pl_yaw,d0
        add.w   d0,d0
        move.w  (a0,d0.w),d4            ; d4 = sin(yaw)
        add.w   #128,d0
        and.w   #510,d0
        move.w  (a0,d0.w),d5            ; d5 = cos(yaw)

        ; Przelicz wektor ruchu dx, dz (24.8)
        moveq   #0,d6                   ; dx
        moveq   #0,d7                   ; dz
        clr.b   pl_moving

        move.b  key_fwd,d0
        or.b    joy_fwd,d0
        beq.s   .no_fw
        move.w  d4,d0
        muls.w  #MOVE_SPEED,d0
        add.l   d0,d6
        move.w  d5,d0
        muls.w  #MOVE_SPEED,d0
        add.l   d0,d7
        st      pl_moving
.no_fw: move.b  key_back,d0
        or.b    joy_back,d0
        beq.s   .no_bk
        move.w  d4,d0
        muls.w  #MOVE_SPEED,d0
        sub.l   d0,d6
        move.w  d5,d0
        muls.w  #MOVE_SPEED,d0
        sub.l   d0,d7
        st      pl_moving
.no_bk: tst.b   key_sl
        beq.s   .no_sl
        move.w  d5,d0
        muls.w  #STRAFE_SPEED,d0
        sub.l   d0,d6
        move.w  d4,d0
        muls.w  #STRAFE_SPEED,d0
        add.l   d0,d7
        st      pl_moving
.no_sl: tst.b   key_sr
        beq.s   .no_sr
        move.w  d5,d0
        muls.w  #STRAFE_SPEED,d0
        add.l   d0,d6
        move.w  d4,d0
        muls.w  #STRAFE_SPEED,d0
        sub.l   d0,d7
        st      pl_moving
.no_sr:
        ; Próba przesunięcia w osi X z kolizją
        move.l  pl_x,d0
        add.l   d6,d0
        move.l  pl_z,d1
        bsr.w   check_collision
        tst.b   d2
        bne.s   .blk_x
        move.l  d0,pl_x
.blk_x:
        ; Próba przesunięcia w osi Z z kolizją
        move.l  pl_x,d0
        move.l  pl_z,d1
        add.l   d7,d1
        bsr.w   check_collision
        tst.b   d2
        bne.s   .blk_z
        move.l  d1,pl_z
.blk_z:
        ; Skok i grawitacja
        tst.b   key_jump
        beq.s   .no_jmp
        tst.b   pl_grounded
        beq.s   .no_jmp
        move.w  #18,pl_vy
        clr.b   pl_grounded
.no_jmp:
        tst.b   pl_grounded
        bne.s   .on_gnd
        move.w  pl_vy,d0
        ext.l   d0
        lsl.l   #8,d0
        add.l   d0,pl_y
        subq.w  #2,pl_vy
        tst.l   pl_y
        bgt.s   .on_gnd
        clr.l   pl_y
        clr.w   pl_vy
        move.b  #1,pl_grounded
.on_gnd:
        ; Head-bob podczas chodzenia
        tst.b   pl_moving
        beq.s   .no_bob
        add.w   #12,gun_bob_phase
        and.w   #255,gun_bob_phase
.no_bob:
        ; Obsługa strzału (błysk, odrzut, amunicja)
        tst.w   gun_flash
        beq.s   .gf0
        subq.w  #1,gun_flash
.gf0:   tst.w   gun_recoil
        beq.s   .gr0
        subq.w  #2,gun_recoil
        bpl.s   .gr0
        clr.w   gun_recoil
.gr0:   move.b  key_fire,d0
        or.b    joy_fire,d0
        beq.s   .up_done
        tst.w   gun_recoil
        bne.s   .up_done
        move.w  #3,gun_flash
        move.w  #12,gun_recoil
        tst.w   pl_ammo
        beq.s   .refill
        subq.w  #1,pl_ammo
        bra.s   .up_done
.refill:
        move.w  #48,pl_ammo
.up_done:
        movem.l (sp)+,d0-d7/a0
        rts

; ----------------------------------------------------------------------------
; check_collision: sprawdza pozycję gracza (d0.l=X 24.8, d1.l=Z 24.8)
; Zwraca d2.b = 1 gdy kolizja, 0 gdy wolno
; ----------------------------------------------------------------------------
check_collision:
        movem.l d0-d1/d3-d7/a0,-(sp)
        asr.l   #8,d0                   ; x w jednostkach świata
        asr.l   #8,d1                   ; z w jednostkach świata
        moveq   #28,d3                  ; promień gracza

        ; Sprawdź listę koliderów AABB z q_level.bin
        ; Gdy QL_NCOLL == 0 (prawdziwa mapa BSP z PAK0.PAK) -> swobodne poruszanie
        lea     q_level_data,a0
        move.w  QL_NCOLL(a0),d7
        beq.s   .ok

        ; Granice głównej hali proceduralnej E1M1
        cmp.w   #-380,d0
        blt.s   .hit
        cmp.w   #380,d0
        bgt.s   .hit
        cmp.w   #-255,d1
        blt.s   .hit
        cmp.w   #1100,d1
        bgt.s   .hit

        move.w  QL_NVERTS(a0),d4
        move.w  QL_NTRIS(a0),d5
        lea     QL_HDR_SZ(a0),a0
        mulu.w  #6,d4                   ; rozmiar tablicy wierzchołków
        add.l   d4,a0
        mulu.w  #16,d5                  ; rozmiar tablicy trójkątów
        add.l   d5,a0
        subq.w  #1,d7
.c_lp:  move.w  (a0)+,d4                ; x0
        sub.w   d3,d4
        move.w  (a0)+,d5                ; z0
        sub.w   d3,d5
        move.w  (a0)+,d6                ; x1
        add.w   d3,d6
        cmp.w   d4,d0
        blt.s   .c_skip
        cmp.w   d6,d0
        bgt.s   .c_skip
        move.w  (a0)+,d6                ; z1
        add.w   d3,d6
        cmp.w   d5,d1
        blt.s   .c_next
        cmp.w   d6,d1
        bgt.s   .c_next
        bra.s   .hit
.c_skip:
        addq.l  #2,a0
.c_next:
        dbf     d7,.c_lp
.ok:    movem.l (sp)+,d0-d1/d3-d7/a0
        moveq   #0,d2
        rts
.hit:   movem.l (sp)+,d0-d1/d3-d7/a0
        moveq   #1,d2
        rts

; ============================================================================
; Czyszczenie okna 3D (Y = 0..415) i Z-bufora
; ============================================================================
clear_viewport_and_zbuf:
        movem.l d0-d7/a0-a5,-(sp)
        ; Wyczyść tylko Y = 0..415 w chunky_buf (416 * 640 = 266 240 B)
        lea     chunky_buf+266240,a0
        moveq   #0,d0
        moveq   #0,d1
        moveq   #0,d2
        moveq   #0,d3
        moveq   #0,d4
        moveq   #0,d5
        moveq   #0,d6
        moveq   #0,d7
        move.l  d0,a2
        move.l  d0,a3
        move.l  d0,a4
        move.l  d0,a5
        move.w  #416-1,a1
.cv_lp:
        REPT 13                         ; 13 * 48 = 624 B
        movem.l d0-d7/a2-a5,-(a0)
        ENDR
        movem.l d0-d3,-(a0)             ; + 16 B = 640 B / linię
        subq.w  #1,a1
        cmpa.w  #-1,a1
        bne.s   .cv_lp
        movem.l (sp)+,d0-d7/a0-a5
        ; Szybkie czyszczenie Z-bufora tylko dla okna Y = 0..415 (fast_clear.i)
        jsr     clear_zbuffer_hud
        rts

; ============================================================================
; Renderowanie poziomu Quake przez Aura3D (transform -> Z-clip -> draw_uv_z_tri)
; ============================================================================
render_quake_world:
        movem.l d0-d7/a0-a6,-(sp)

        ; Ustaw pozycję kamery w jednostkach świata
        move.l  pl_x,d0
        asr.l   #8,d0
        move.w  d0,cam_wx
        move.l  pl_y,d0
        asr.l   #8,d0
        ; Dodaj delikatny head-bob w osi Y
        tst.b   pl_moving
        beq.s   .nb_cam
        lea     sin_tab,a0
        move.w  gun_bob_phase,d1
        add.w   d1,d1
        move.w  (a0,d1.w),d1
        asr.w   #6,d1                   ; -4..+4
        add.w   d1,d0
.nb_cam:
        move.w  d0,cam_wy
        move.l  pl_z,d0
        asr.l   #8,d0
        move.w  d0,cam_wz

        ; sin(yaw) i cos(yaw) do transformacji świata do przestrzeni kamery
        lea     sin_tab,a0
        move.w  pl_yaw,d0
        add.w   d0,d0
        move.w  (a0,d0.w),d4            ; d4 = sin(yaw)
        add.w   #128,d0
        and.w   #510,d0
        move.w  (a0,d0.w),d5            ; d5 = cos(yaw)
        move.w  d4,cam_sy
        move.w  d5,cam_cy

        ; 1. Przekształć wszystkie wierzchołki do przestrzeni kamery -> cam_verts_buf
        lea     q_level_data,a0
        move.w  QL_NVERTS(a0),d7
        move.w  d7,lvl_nverts
        move.w  QL_NTRIS(a0),lvl_ntris
        lea     QL_HDR_SZ(a0),a1        ; źródłowe wierzchołki (x.w, y.w, z.w)
        lea     cam_verts_buf,a2        ; wyjście: (cx.w, cy.w, cz.w)
        move.w  cam_wx,a3
        move.w  cam_wy,a4
        move.w  cam_wz,a5
        subq.w  #1,d7
        bmi.w   .rq_done
.xf_lp:
        move.w  (a1)+,d0
        sub.w   a3,d0                   ; dx = vx - cam_x
        move.w  (a1)+,d1
        sub.w   a4,d1                   ; dy = vy - cam_y
        move.w  (a1)+,d2
        sub.w   a5,d2                   ; dz = vz - cam_z

        ; Obrót odwrotny wokół osi Y (kamera patrzy w +Z):
        ; cx =  dx*cos - dz*sin
        ; cz =  dx*sin + dz*cos
        move.w  d0,d3
        muls.w  d5,d3                   ; dx * cos
        move.w  d2,d6
        muls.w  d4,d6                   ; dz * sin
        sub.l   d6,d3
        asr.l   #8,d3
        move.w  d3,(a2)+                ; cx

        move.w  d1,(a2)+                ; cy

        muls.w  d4,d0                   ; dx * sin
        muls.w  d5,d2                   ; dz * cos
        add.l   d2,d0
        asr.l   #8,d0
        move.w  d0,(a2)+                ; cz
        dbf     d7,.xf_lp

        ; 2. Iteruj po trójkątach, przytnij do Z_NEAR_CLIP, rzutuj i rysuj przez Aura3D!
        move.l  a1,a0                   ; a0 wskazuje na tablicę trójkątów (16 B/tri)
        lea     cam_verts_buf,a1
        lea     q_textures_data,a2
        move.w  lvl_ntris,d7
        subq.w  #1,d7
        bmi.w   .rq_done

.tri_lp:
        move.w  (a0)+,d0                ; i0
        mulu.w  #6,d0
        move.w  (a0)+,d1                ; i1
        mulu.w  #6,d1
        move.w  (a0)+,d2                ; i2
        mulu.w  #6,d2

        ; Załaduj 3 wierzchołki w przestrzeni kamery + UV do poly_in (3 x 10 B)
        lea     poly_in,a3
        lea     (a1,d0.w),a4
        move.w  (a4)+,(a3)+             ; cx0
        move.w  (a4)+,(a3)+             ; cy0
        move.w  (a4)+,d3                ; cz0
        move.w  d3,(a3)+
        moveq   #0,d6
        move.b  (a0)+,d6                ; u0
        move.w  d6,(a3)+
        move.b  (a0)+,d6                ; v0
        move.w  d6,(a3)+

        lea     (a1,d1.w),a4
        move.w  (a4)+,(a3)+             ; cx1
        move.w  (a4)+,(a3)+             ; cy1
        move.w  (a4)+,d4                ; cz1
        move.w  d4,(a3)+
        move.b  (a0)+,d6                ; u1
        move.w  d6,(a3)+
        move.b  (a0)+,d6                ; v1
        move.w  d6,(a3)+

        lea     (a1,d2.w),a4
        move.w  (a4)+,(a3)+             ; cx2
        move.w  (a4)+,(a3)+             ; cy2
        move.w  (a4)+,d5                ; cz2
        move.w  d5,(a3)+
        move.b  (a0)+,d6                ; u2
        move.w  d6,(a3)+
        move.b  (a0)+,d6                ; v2
        move.w  d6,(a3)+

        move.w  (a0)+,cur_tex_id
        move.w  (a0)+,cur_shade

        ; Szybkie odrzucenie: jeśli wszystkie 3 wierzchołki za Z_NEAR_CLIP -> pomiń
        moveq   #0,d6
        cmp.w   #Z_NEAR_CLIP,d3
        blt.s   .i0_out
        addq.w  #1,d6
.i0_out:
        cmp.w   #Z_NEAR_CLIP,d4
        blt.s   .i1_out
        addq.w  #1,d6
.i1_out:
        cmp.w   #Z_NEAR_CLIP,d5
        blt.s   .i2_out
        addq.w  #1,d6
.i2_out:
        tst.w   d6
        beq.w   .next_tri

        ; Animacja UV dla lawy (tex 4) i portalu Slipgate (tex 5)
        clr.w   v2_uv_anim_u
        clr.w   v2_uv_anim_v
        move.w  cur_tex_id,d0
        cmp.w   #4,d0
        bne.s   .chk_t5
        move.l  frame_cnt,d1
        and.w   #127,d1
        move.w  d1,v2_uv_anim_u
        bra.s   .uv_ok
.chk_t5:
        cmp.w   #5,d0
        bne.s   .uv_ok
        move.l  frame_cnt,d1
        add.w   d1,d1
        and.w   #127,d1
        move.w  d1,v2_uv_anim_v
.uv_ok:
        ; Adres tekstury 128x128 (tex_id << 14)
        move.w  cur_tex_id,d0
        and.l   #$ff,d0
        lsl.l   #8,d0
        lsl.l   #6,d0
        lea     (a2,d0.l),a5
        move.l  a5,cur_tex_ptr

        ; Jeśli wszystkie 3 wierzchołki wewnątrz (d6 == 3), szybka ścieżka bez clipu!
        cmp.w   #3,d6
        bne.s   .do_clip
        movem.l d7/a0-a2,-(sp)
        lea     poly_in,a0
        bsr.w   project_and_draw_tri
        movem.l (sp)+,d7/a0-a2
        bra.s   .next_tri

.do_clip:
        movem.l d7/a0-a2,-(sp)
        bsr.w   clip_tri_znear_and_draw
        movem.l (sp)+,d7/a0-a2

.next_tri:
        dbf     d7,.tri_lp

.rq_done:
        clr.w   v2_uv_anim_u
        clr.w   v2_uv_anim_v
        movem.l (sp)+,d0-d7/a0-a6
        rts

; ============================================================================
; Przycinanie Sutherland-Hodgman trójkąta poly_in (3 x 10B) do Z = Z_NEAR_CLIP
; i rzutowanie wynikowych 1 lub 2 trójkątów do draw_uv_z_tri
; ============================================================================
clip_tri_znear_and_draw:
        lea     poly_in,a0
        lea     poly_out,a1
        moveq   #0,d6                   ; liczba wierzchołków wyjściowych

        moveq   #2,d7                   ; 3 krawędzie: (0->1), (1->2), (2->0)
        lea     poly_in+20,a2           ; prev = v2
.ce_lp:
        ; Sprawdź czy prev i curr są wewnątrz (z >= Z_NEAR_CLIP)
        move.w  4(a2),d0                ; prev.z
        move.w  4(a0),d1                ; curr.z
        cmp.w   #Z_NEAR_CLIP,d0
        sge     d2                      ; d2 = $ff jeśli prev wewnątrz
        cmp.w   #Z_NEAR_CLIP,d1
        sge     d3                      ; d3 = $ff jeśli curr wewnątrz

        tst.b   d2
        beq.s   .prev_out
        ; prev wewnątrz: jeśli curr na zewnątrz -> dodaj przecięcie
        tst.b   d3
        bne.s   .emit_curr
        bsr.w   emit_z_intersect
        bra.s   .ce_next
.prev_out:
        ; prev na zewnątrz: jeśli curr wewnątrz -> dodaj przecięcie, potem curr
        tst.b   d3
        beq.s   .ce_next
        bsr.w   emit_z_intersect
.emit_curr:
        move.l  (a0),(a1)+
        move.l  4(a0),(a1)+
        move.w  8(a0),(a1)+
        addq.w  #1,d6
.ce_next:
        move.l  a0,a2                   ; prev = curr
        lea     10(a0),a0               ; curr++
        dbf     d7,.ce_lp

        cmp.w   #3,d6
        blt.s   .cd_done

        ; Trójkąt 0: (out[0], out[1], out[2])
        lea     poly_out,a0
        bsr.w   project_and_draw_tri

        cmp.w   #4,d6
        blt.s   .cd_done
        ; Trójkąt 1: (out[0], out[2], out[3])
        lea     poly_tmp,a3
        lea     poly_out,a0
        move.l  (a0),(a3)+
        move.l  4(a0),(a3)+
        move.w  8(a0),(a3)+
        lea     poly_out+20,a0
        move.l  (a0),(a3)+
        move.l  4(a0),(a3)+
        move.w  8(a0),(a3)+
        lea     poly_out+30,a0
        move.l  (a0),(a3)+
        move.l  4(a0),(a3)+
        move.w  8(a0),(a3)+
        lea     poly_tmp,a0
        bsr.w   project_and_draw_tri
.cd_done:
        rts

; ----------------------------------------------------------------------------
; emit_z_intersect: przecina krawędź a2(prev) -> a0(curr) z Z = Z_NEAR_CLIP
; Zapisuje wynikowy wierzchołek do (a1)+ i inkrementuje d6
; ----------------------------------------------------------------------------
emit_z_intersect:
        movem.l d0-d5,-(sp)
        move.w  4(a2),d0                ; z0
        move.w  4(a0),d1                ; z1
        sub.w   d0,d1                   ; dz = z1 - z0
        bne.s   .ez_nz
        moveq   #1,d1
.ez_nz:
        move.w  #Z_NEAR_CLIP,d2
        sub.w   d0,d2                   ; num = Z_NEAR - z0
        ext.l   d2
        lsl.l   #8,d2                   ; num * 256
        divs.w  d1,d2                   ; d2 = t (0..256)

        ; Interpolacja X
        move.w  (a0),d3
        sub.w   (a2),d3
        muls.w  d2,d3
        asr.l   #8,d3
        add.w   (a2),d3
        move.w  d3,(a1)+

        ; Interpolacja Y
        move.w  2(a0),d3
        sub.w   2(a2),d3
        muls.w  d2,d3
        asr.l   #8,d3
        add.w   2(a2),d3
        move.w  d3,(a1)+

        ; Z = Z_NEAR_CLIP
        move.w  #Z_NEAR_CLIP,(a1)+

        ; Interpolacja U
        move.w  6(a0),d3
        sub.w   6(a2),d3
        muls.w  d2,d3
        asr.l   #8,d3
        add.w   6(a2),d3
        move.w  d3,(a1)+

        ; Interpolacja V
        move.w  8(a0),d3
        sub.w   8(a2),d3
        muls.w  d2,d3
        asr.l   #8,d3
        add.w   8(a2),d3
        move.w  d3,(a1)+

        addq.w  #1,d6
        movem.l (sp)+,d0-d5
        rts

; ============================================================================
; Rzutuje 3 wierzchołki w (a0) (3 x 10 B) i wywołuje Aura3D draw_uv_z_tri
; ============================================================================
project_and_draw_tri:
        lea     v2_tri_pkt,a4
        moveq   #2,d7
.pd_lp:
        move.w  (a0)+,d0                ; cx
        move.w  (a0)+,d1                ; cy
        move.w  (a0)+,d2                ; cz (>= Z_NEAR_CLIP)
        ; sx = 320 + cx * FOV_SCALE / cz
        muls.w  #FOV_SCALE,d0
        divs.w  d2,d0
        add.w   #SCREEN_CX,d0
        move.w  d0,(a4)+
        ; sy = 208 - cy * FOV_SCALE / cz
        muls.w  #FOV_SCALE,d1
        divs.w  d2,d1
        move.w  #SCREEN_CY,d3
        sub.w   d1,d3
        move.w  d3,(a4)+
        ; sz = cz * 4 (skala Z-bufora 16-bit Aura3D)
        move.w  d2,d3
        cmp.w   #8000,d3
        ble.s   .sz_ok
        move.w  #8000,d3
.sz_ok: lsl.w   #2,d3
        move.w  d3,(a4)+
        ; u, v
        move.w  (a0)+,(a4)+
        move.w  (a0)+,(a4)+
        dbf     d7,.pd_lp

        ; Wywołaj oficjalny rasteryzer Aura3D:
        lea     v2_tri_pkt,a4
        move.l  cur_tex_ptr,a5
        move.w  cur_shade,d7
        ; Subtelne przyciemnienie odległych ścian (klimat Quake!)
        move.w  4(a4),d0
        cmp.w   #2600,d0
        blt.s   .sh_ok
        subq.w  #1,d7
        cmp.w   #4000,d0
        blt.s   .sh_ok
        subq.w  #1,d7
.sh_ok: cmp.w   #3,d7
        bge.s   .sh_lo
        moveq   #3,d7
.sh_lo: cmp.w   #15,d7
        ble.s   .sh_hi
        moveq   #15,d7
.sh_hi:
        jsr     draw_uv_z_tri
        rts

; ============================================================================
; Celownik i widok broni (Double-Barrel Shotgun / Nailgun w klimacie Quake)
; ============================================================================
draw_weapon_and_crosshair:
        movem.l d0-d7/a0,-(sp)

        ; Celownik na środku ekranu (320, 208)
        lea     chunky_buf,a0
        move.l  #208*640+314,d0
        add.l   d0,a0
        move.b  #253,d1                 ; pomarańczowo-czerwony celownik Quake
        moveq   #12,d2
.xh_h:  move.b  d1,(a0)+
        dbf     d2,.xh_h
        lea     chunky_buf+202*640+320,a0
        moveq   #12,d2
.xh_v:  move.b  d1,(a0)
        lea     640(a0),a0
        dbf     d2,.xh_v

        ; Oblicz offset broni (bobbing + odrzut)
        lea     sin_tab,a0
        move.w  gun_bob_phase,d0
        add.w   d0,d0
        move.w  (a0,d0.w),d1
        asr.w   #5,d1                   ; dx = -8..+8
        move.w  gun_bob_phase,d0
        add.w   #64,d0
        and.w   #255,d0
        add.w   d0,d0
        move.w  (a0,d0.w),d2
        tst.w   d2
        bpl.s   .abs_b
        neg.w   d2
.abs_b: asr.w   #5,d2                   ; dy = 0..8
        add.w   gun_recoil,d2           ; odrzut w dół

        ; Baza broni: x = 286 + dx, y = 330 + dy
        move.w  #286,d4
        add.w   d1,d4
        move.w  #330,d5
        add.w   d2,d5

        ; Błysk wystrzału (muzzle flash)
        tst.w   gun_flash
        beq.s   .no_fl
        move.w  d4,d0
        add.w   #12,d0
        move.w  d5,d1
        sub.w   #24,d1
        moveq   #44,d2
        moveq   #28,d3
        move.b  #171,d6                 ; jasny żółto-pomarańczowy błysk
        bsr.w   fill_rect_chunky
        move.w  d4,d0
        add.w   #20,d0
        move.w  d5,d1
        sub.w   #16,d1
        moveq   #28,d2
        moveq   #16,d3
        move.b  #248,d6                 ; biały rdzeń błysku
        bsr.w   fill_rect_chunky
.no_fl:
        ; Korpus broni (dwulufowa strzelba / nailgun)
        move.w  d4,d0
        move.w  d5,d1
        moveq   #26,d2
        moveq   #84,d3
        move.b  #122,d6                 ; stalowa lewa lufa
        bsr.w   fill_rect_chunky
        move.w  d4,d0
        add.w   #42,d0
        move.w  d5,d1
        moveq   #26,d2
        moveq   #84,d3
        move.b  #120,d6                 ; stalowa prawa lufa
        bsr.w   fill_rect_chunky
        ; Jasne krawędzie luf
        move.w  d4,d0
        add.w   #4,d0
        move.w  d5,d1
        moveq   #6,d2
        moveq   #78,d3
        move.b  #136,d6
        bsr.w   fill_rect_chunky
        move.w  d4,d0
        add.w   #46,d0
        move.w  d5,d1
        moveq   #6,d2
        moveq   #78,d3
        move.b  #136,d6
        bsr.w   fill_rect_chunky
        ; Łoże broni (brązowe drewno/metal)
        move.w  d4,d0
        sub.w   #8,d0
        move.w  d5,d1
        add.w   #44,d1
        moveq   #84,d2
        moveq   #42,d3
        move.b  #34,d6
        bsr.w   fill_rect_chunky
        ; Przyrządy celownicze
        move.w  d4,d0
        add.w   #26,d0
        move.w  d5,d1
        add.w   #12,d1
        moveq   #16,d2
        moveq   #32,d3
        move.b  #116,d6
        bsr.w   fill_rect_chunky

        movem.l (sp)+,d0-d7/a0
        rts

; ============================================================================
; Pasek statusu Quake HUD (Y = 416..479)
; ============================================================================
draw_quake_hud:
        movem.l d0-d7/a0,-(sp)

        ; Ciemne tło HUD-a
        moveq   #0,d0
        move.w  #416,d1
        move.w  #640,d2
        moveq   #64,d3
        move.b  #252,d6
        bsr.w   fill_rect_chunky

        ; Górna złota linia oddzielająca
        moveq   #0,d0
        move.w  #416,d1
        move.w  #640,d2
        moveq   #2,d3
        move.b  #249,d6
        bsr.w   fill_rect_chunky

        ; 3 panele statusu: ARMOR, HEALTH, AMMO + panel INFO
        move.w  #20,d0
        move.w  #424,d1
        move.w  #130,d2
        moveq   #48,d3
        move.b  #251,d6
        bsr.w   fill_rect_chunky

        move.w  #170,d0
        move.w  #424,d1
        move.w  #130,d2
        moveq   #48,d3
        move.b  #251,d6
        bsr.w   fill_rect_chunky

        move.w  #320,d0
        move.w  #424,d1
        move.w  #130,d2
        moveq   #48,d3
        move.b  #251,d6
        bsr.w   fill_rect_chunky

        move.w  #470,d0
        move.w  #424,d1
        move.w  #150,d2
        moveq   #48,d3
        move.b  #251,d6
        bsr.w   fill_rect_chunky

        ; Paski wartości w panelach (proste, czytelne i szybkie)
        ; ARMOR (niebieski)
        move.w  #32,d0
        move.w  #450,d1
        move.w  pl_armor,d2
        moveq   #12,d3
        move.b  #255,d6
        bsr.w   fill_rect_chunky

        ; HEALTH (zielony)
        move.w  #182,d0
        move.w  #450,d1
        move.w  pl_health,d2
        moveq   #12,d3
        move.b  #254,d6
        bsr.w   fill_rect_chunky

        ; AMMO (złoty)
        move.w  #332,d0
        move.w  #450,d1
        move.w  pl_ammo,d2
        add.w   d2,d2
        moveq   #12,d3
        move.b  #249,d6
        bsr.w   fill_rect_chunky

        ; Napisy bitmapowe 5x7
        lea     str_armor(pc),a0
        move.w  #44,d0
        move.w  #432,d1
        move.b  #249,d6
        bsr.w   draw_text5x7

        lea     str_health(pc),a0
        move.w  #190,d0
        move.w  #432,d1
        move.b  #249,d6
        bsr.w   draw_text5x7

        lea     str_ammo(pc),a0
        move.w  #348,d0
        move.w  #432,d1
        move.b  #249,d6
        bsr.w   draw_text5x7

        lea     str_map(pc),a0
        move.w  #484,d0
        move.w  #432,d1
        move.b  #248,d6
        bsr.w   draw_text5x7

        lea     str_engine(pc),a0
        move.w  #484,d0
        move.w  #450,d1
        move.b  #196,d6
        bsr.w   draw_text5x7

        movem.l (sp)+,d0-d7/a0
        rts

str_armor:  dc.b "ARMOR",0
str_health: dc.b "HEALTH",0
str_ammo:   dc.b "AMMO",0
str_map:    dc.b "E1M1 SLIPGATE",0
str_engine: dc.b "AURA3D AGA",0
        even

; ============================================================================
; Wypełnienie prostokąta w buforze chunky_buf (z przycinaniem do 640x480)
; Wejście: d0.w=x, d1.w=y, d2.w=w, d3.w=h, d6.b=kolor
; ============================================================================
fill_rect_chunky:
        movem.l d0-d5/a0-a1,-(sp)
        tst.w   d0
        bpl.s   .fr_x0
        add.w   d0,d2
        moveq   #0,d0
.fr_x0: cmp.w   #640,d0
        bge.s   .fr_done
        move.w  d0,d4
        add.w   d2,d4
        cmp.w   #640,d4
        ble.s   .fr_x1
        move.w  #640,d2
        sub.w   d0,d2
.fr_x1: tst.w   d2
        ble.s   .fr_done

        tst.w   d1
        bpl.s   .fr_y0
        add.w   d1,d3
        moveq   #0,d1
.fr_y0: cmp.w   #480,d1
        bge.s   .fr_done
        move.w  d1,d4
        add.w   d3,d4
        cmp.w   #480,d4
        ble.s   .fr_y1
        move.w  #480,d3
        sub.w   d1,d3
.fr_y1: tst.w   d3
        ble.s   .fr_done

        lea     chunky_buf,a0
        mulu.w  #640,d1
        add.l   d1,a0
        add.w   d0,a0
        subq.w  #1,d3
        subq.w  #1,d2
.fr_ylp:
        move.l  a0,a1
        move.w  d2,d4
.fr_xlp:
        move.b  d6,(a1)+
        dbf     d4,.fr_xlp
        lea     640(a0),a0
        dbf     d3,.fr_ylp
.fr_done:
        movem.l (sp)+,d0-d5/a0-a1
        rts

; ============================================================================
; Minimalny generator napisów 5x7 (wielkie litery A-Z, cyfry 0-9, spacja)
; Wejście: a0=tekst, d0.w=x, d1.w=y, d6.b=kolor
; ============================================================================
draw_text5x7:
        movem.l d0-d5/a0-a3,-(sp)
        lea     chunky_buf,a1
        mulu.w  #640,d1
        add.l   d1,a1
        add.w   d0,a1
.dt_ch:
        moveq   #0,d0
        move.b  (a0)+,d0
        beq.s   .dt_done
        cmp.b   #' ',d0
        beq.s   .dt_adv
        sub.b   #'0',d0
        cmp.b   #43,d0
        bhi.s   .dt_adv
        lea     font_5x7,a2
        mulu.w  #7,d0
        add.l   d0,a2
        move.l  a1,a3
        moveq   #6,d2
.dt_row:
        move.b  (a2)+,d3
        moveq   #4,d4
.dt_col:
        btst    d4,d3
        beq.s   .dt_sk
        moveq   #4,d5
        sub.w   d4,d5
        move.b  d6,(a3,d5.w)
.dt_sk: dbf     d4,.dt_col
        lea     640(a3),a3
        dbf     d2,.dt_row
.dt_adv:
        addq.l  #7,a1
        bra.s   .dt_ch
.dt_done:
        movem.l (sp)+,d0-d5/a0-a3
        rts

; ============================================================================
; Moduły silnika Aura3D AGA v2.1.0 (wspólne z Astral Frontier: Solaris)
; ============================================================================
        include "../engine/sincos_tab.i"
        include "../engine/gfx_engine.i"
        include "../engine/c2p_chunky.i"
        include "../engine/aura3d_raster.i"
        include "../engine/thea1200_hw.i"

; ============================================================================
; Dane stałe (ROM / Fast RAM)
; ============================================================================
        section quake_data,data_p
        even
recip_table_32:
        incbin  "../engine/recip_table_32.bin"
shade_lut_v2:
        incbin  "../data/q_shade_lut.bin"
q_pal256_data:
        incbin  "../data/q_pal256.bin"
q_textures_data:
        incbin  "../data/q_textures.bin"
q_level_data:
        incbin  "../data/q_level.bin"

        even
; Prosty font 5x7 indeksowany od ASCII '0' (48) do 'Z' (90) -> 43 znaki x 7 B
font_5x7:
        ; '0'-'9'
        dc.b %01110,%10001,%10011,%10101,%11001,%10001,%01110 ; 0
        dc.b %00100,%01100,%00100,%00100,%00100,%00100,%01110 ; 1
        dc.b %01110,%10001,%00001,%00110,%01000,%10000,%11111 ; 2
        dc.b %11110,%00001,%00001,%01110,%00001,%00001,%11110 ; 3
        dc.b %00010,%00110,%01010,%10010,%11111,%00010,%00010 ; 4
        dc.b %11111,%10000,%11110,%00001,%00001,%10001,%01110 ; 5
        dc.b %01110,%10000,%11110,%10001,%10001,%10001,%01110 ; 6
        dc.b %11111,%00001,%00010,%00100,%01000,%01000,%01000 ; 7
        dc.b %01110,%10001,%10001,%01110,%10001,%10001,%01110 ; 8
        dc.b %01110,%10001,%10001,%01111,%00001,%00001,%01110 ; 9
        ; ':' ';' '<' '=' '>' '?' '@'
        dc.b %00000,%00100,%00100,%00000,%00100,%00100,%00000
        dc.b %00000,%00100,%00100,%00000,%00100,%00100,%01000
        dc.b %00010,%00100,%01000,%10000,%01000,%00100,%00010
        dc.b %00000,%00000,%11111,%00000,%11111,%00000,%00000
        dc.b %01000,%00100,%00010,%00001,%00010,%00100,%01000
        dc.b %01110,%10001,%00010,%00100,%00100,%00000,%00100
        dc.b %01110,%10001,%10111,%10101,%10110,%10000,%01110
        ; 'A'-'Z'
        dc.b %01110,%10001,%10001,%11111,%10001,%10001,%10001 ; A
        dc.b %11110,%10001,%10001,%11110,%10001,%10001,%11110 ; B
        dc.b %01110,%10001,%10000,%10000,%10000,%10001,%01110 ; C
        dc.b %11100,%10010,%10001,%10001,%10001,%10010,%11100 ; D
        dc.b %11111,%10000,%10000,%11110,%10000,%10000,%11111 ; E
        dc.b %11111,%10000,%10000,%11110,%10000,%10000,%10000 ; F
        dc.b %01110,%10001,%10000,%10111,%10001,%10001,%01110 ; G
        dc.b %10001,%10001,%10001,%11111,%10001,%10001,%10001 ; H
        dc.b %01110,%00100,%00100,%00100,%00100,%00100,%01110 ; I
        dc.b %00111,%00010,%00010,%00010,%10010,%10010,%01100 ; J
        dc.b %10001,%10010,%10100,%11000,%10100,%10010,%10001 ; K
        dc.b %10000,%10000,%10000,%10000,%10000,%10000,%11111 ; L
        dc.b %10001,%11011,%10101,%10001,%10001,%10001,%10001 ; M
        dc.b %10001,%11001,%10101,%10011,%10001,%10001,%10001 ; N
        dc.b %01110,%10001,%10001,%10001,%10001,%10001,%01110 ; O
        dc.b %11110,%10001,%10001,%11110,%10000,%10000,%10000 ; P
        dc.b %01110,%10001,%10001,%10001,%10101,%10010,%01101 ; Q
        dc.b %11110,%10001,%10001,%11110,%10100,%10010,%10001 ; R
        dc.b %01111,%10000,%10000,%01110,%00001,%00001,%11110 ; S
        dc.b %11111,%00100,%00100,%00100,%00100,%00100,%00100 ; T
        dc.b %10001,%10001,%10001,%10001,%10001,%10001,%01110 ; U
        dc.b %10001,%10001,%10001,%10001,%10001,%01010,%00100 ; V
        dc.b %10001,%10001,%10001,%10001,%10101,%11011,%10001 ; W
        dc.b %10001,%10001,%01010,%00100,%01010,%10001,%10001 ; X
        dc.b %10001,%10001,%01010,%00100,%00100,%00100,%00100 ; Y
        dc.b %11111,%00001,%00010,%00100,%01000,%10000,%11111 ; Z

; ============================================================================
; Bufory zmienne (Fast RAM — 100% JIT-safe, zero zapisów w section code!)
; ============================================================================
        section quake_bss,bss_p
        even
pl_x:           ds.l 1
pl_y:           ds.l 1
pl_z:           ds.l 1
pl_yaw:         ds.w 1
pl_vy:          ds.w 1
pl_health:      ds.w 1
pl_armor:       ds.w 1
pl_ammo:        ds.w 1
pl_grounded:    ds.b 1
pl_moving:      ds.b 1

gun_flash:      ds.w 1
gun_recoil:     ds.w 1
gun_bob_phase:  ds.w 1
frame_cnt:      ds.l 1

cam_wx:         ds.w 1
cam_wy:         ds.w 1
cam_wz:         ds.w 1
cam_sy:         ds.w 1
cam_cy:         ds.w 1
lvl_nverts:     ds.w 1
lvl_ntris:      ds.w 1
cur_tex_id:     ds.w 1
cur_shade:      ds.w 1
cur_tex_ptr:    ds.l 1

quit_flag:      ds.b 1
kbd_last_raw:   ds.b 1
key_fwd:        ds.b 1
key_back:       ds.b 1
key_left:       ds.b 1
key_right:      ds.b 1
key_sl:         ds.b 1
key_sr:         ds.b 1
key_fire:       ds.b 1
key_jump:       ds.b 1
joy_fwd:        ds.b 1
joy_back:       ds.b 1
joy_left:       ds.b 1
joy_right:      ds.b 1
joy_fire:       ds.b 1
                even

; Bufory przycinania wielokątów 3D i pakietu dla draw_uv_z_tri
poly_in:        ds.w 5*4
poly_out:       ds.w 5*6
poly_tmp:       ds.w 5*4

; Zmienne wewnętrzne rasteryzera Aura3D (draw_uv_z_tri)
v2_tex_ptr:     ds.l 1
v2_shade_ptr:   ds.l 1
v2_dz:          ds.l 1
v2_du:          ds.l 1
v2_ymin:        ds.w 1
v2_ymax:        ds.w 1
v2_cur_y:       ds.w 1
v2_uv_anim_u:   ds.w 1
v2_uv_anim_v:   ds.w 1
v2_verts:       ds.w 15
v2_tri_pkt:     ds.w 15
v2_edge_buf:    ds.b 480*40

; Wskaźniki na 8 bitplanów AGA (wypełniane przez sys_takeover / gfx_engine.i)
draw_bpl1:      ds.l 1
draw_bpl2:      ds.l 1
draw_bpl3:      ds.l 1
draw_bpl4:      ds.l 1
draw_bpl5:      ds.l 1
draw_bpl6:      ds.l 1
draw_bpl7:      ds.l 1
draw_bpl8:      ds.l 1

; Przekształcone wierzchołki w przestrzeni kamery (do 4096 wierzchołków x 6 B)
cam_verts_buf:  ds.w 3*4096

; Główne bufory Aura3D AGA 640x480
        even
chunky_buf:     ds.b 640*480            ; 307 200 B
zbuf_3d:        ds.w 640*480            ; 614 400 B (16-bit Z-Buffer)
