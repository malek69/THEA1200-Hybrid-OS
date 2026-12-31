# Ustawienia `Redquark Amiberry-Lite` na `THEA1200`

[← Powrót do Home](Home.md)

Wszystkie poniższe wartości zostały **zweryfikowane bezpośrednio z dumpa konsoli** (`backups/dump_20260102_102044/carousel/`).

## Kickstarty (`amiberry.conf`)
Systemowe ROM-y na `THEA1200` używają **podkreślenia `_`**, a nie kropki:

| Zastosowanie | Ścieżka |
|---|---|
| Standardowo (`A1200`) | `/usr/share/amiberry/kickstarts/kick40068_A1200.rom` (fallback: `kick40068.A1200` lub z USB `THEA1200/Kickstarts/kick40068.A1200`) |
| Dema / konfigi `A4000` (`68040`/`68060`) | `/usr/share/amiberry/kickstarts/kick40068_A4000.rom` |
| Gry `CD32` | `THEA1200/Kickstarts/kick40060.CD32` |
| Paczka `AmigaVision` | `AmigaVision/AmigaVision.rom` |

## Pamięć i adresowanie (kluczowe!)
- `chipmem_size` jest liczone w **krokach po `512 KB`**:
  - **`chipmem_size=4` = `2 MB` Chip RAM** (standard AGA/A4000).
  - Nie ustawiaj `chipmem_size=16` (`8 MB` Chip) — kończy emulator **`kodem 1`**.
- Pamięć rozszerzeń dawaj przez **`fastmem_size=8`** i **`z3mem_size=64`**.
- **Zawsze ustawiaj `cpu_24bit_addressing=false`**, gdy używasz `z3mem_size=64` — inaczej `68EC020` / `A1200` ogranicza magistralę do `16 MB` i ignoruje cały Zorro III RAM (`cant allocate expmem` / `not enough memory available`).

## Geometria `.hdf` (RDB vs pojedyncza partycja)
- Jeśli pierwsze 4 bajty `.hdf` to **`RDSK`** (obraz RDB): **`hardfile2=rw,DH0:<path>,0,0,0,512,0,,uae0`**.
- Jeśli to zwykła pojedyncza partycja (np. `DOS\1`): **`hardfile2=rw,DH0:<path>,32,1,2,512,0,,uae0`**.
- Karuzela (`launch_item()`) wykrywa `RDSK` automatycznie, gdy obok `.hdf` nie ma własnego pliku `.cfg`.

## Wspierane modele (`--model`) i klucze `THEA1200`
- **Flagi CLI `usr__bin__amiberry`:** `--model <Amiga Model>`, `--config <file>`, `--autoload <file>`, `--cdimage <file>`, `--statefile <file>`.
- **Wspierane modele:** `A1000`, `A500`, `A500P`, `A600`, `A2000`, `A3000`, `A1200`, `A4000`, `CD32`, `CDTV` (oraz profile `A500R130`, `A1200R310`).
- **Klucze `amiberry.*` w binarce `THEA1200`:** `amiberry.gfx_scale`, `amiberry.gfx_dynamic_safe_zone`, `amiberry.ignore_gui`, `amiberry.joyport_allow_quit`, `amiberry.joyport_hotbutton`, `amiberry.force_jit`, `amiberry.force_fpu_jit`, `amiberry.ignore_keycodes`, `amiberry.playlist`.
- **Klucze `manhattan.*`:** `manhattan.amiga_model`, `manhattan.cpu_speed` (`0`…`3`), `manhattan.joyport0_is_default`, `manhattan.joyport1_is_default`.
- **Domyślne z `amiberry.conf`:** `default_multithreaded_drawing=yes`, `default_sound_buffer=8192`, `default_joystick_deadzone=33`, `allow_display_settings_from_xml=yes`, `gui_theme_font_name=AmigaTopaz.ttf`.
