#include "pic.h"
#include "io.h"

#define PIC1_CMD  0x20
#define PIC1_DATA 0x21
#define PIC2_CMD  0xA0
#define PIC2_DATA 0xA1

#define PIC_EOI   0x20

/*
 * Remap Master PIC (IRQ 0–7)  -> INT 32–39 (0x20–0x27)
 * Remap Slave  PIC (IRQ 8–15) -> INT 40–47 (0x28–0x2F)
 *
 * By default, BIOS maps IRQ 0–7 to INT 8–15, which collides with
 * CPU exceptions (e.g., Double Fault = INT 8). Remapping fixes that.
 */
void pic_remap(void) {
    uint8_t mask1 = inb(PIC1_DATA); /* Save existing masks */
    uint8_t mask2 = inb(PIC2_DATA);

    /* ICW1: start initialization sequence in cascade mode */
    outb(PIC1_CMD, 0x11); io_wait();
    outb(PIC2_CMD, 0x11); io_wait();

    /* ICW2: set vector offsets */
    outb(PIC1_DATA, 0x20); io_wait(); /* Master -> INT 32 */
    outb(PIC2_DATA, 0x28); io_wait(); /* Slave  -> INT 40 */

    /* ICW3: tell Master/Slave how they are wired together */
    outb(PIC1_DATA, 0x04); io_wait(); /* Slave PIC is at IRQ2 (bit 2) */
    outb(PIC2_DATA, 0x02); io_wait(); /* Slave cascade identity = 2 */

    /* ICW4: set 8086/88 mode */
    outb(PIC1_DATA, 0x01); io_wait();
    outb(PIC2_DATA, 0x01); io_wait();

    /* Restore saved masks */
    outb(PIC1_DATA, mask1);
    outb(PIC2_DATA, mask2);
}

/* Tell the PIC(s) we finished handling an IRQ */
void pic_send_eoi(uint8_t irq) {
    if (irq >= 8) {
        outb(PIC2_CMD, PIC_EOI);
    }
    outb(PIC1_CMD, PIC_EOI);
}
