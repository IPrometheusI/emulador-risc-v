#include "core.h"

#include <stdarg.h>

bool framebuffer_dirty = false;

int tracePrintf(const char *fmt, ...) {
    (void)fmt;
    return 0;
}

typedef struct {
    int register_value;
} DummyDeviceContext;

static bool dummyRead(MMIODevice *device, int address, int *out_value) {
    if (device == NULL || out_value == NULL || device->context == NULL) {
        return false;
    }

    DummyDeviceContext *ctx = (DummyDeviceContext *)device->context;
    int offset = address - device->base_address;
    if (offset != 0) {
        return false;
    }
    *out_value = ctx->register_value;
    return true;
}

static bool dummyWrite(MMIODevice *device, int address, int value) {
    if (device == NULL || device->context == NULL) {
        return false;
    }

    DummyDeviceContext *ctx = (DummyDeviceContext *)device->context;
    int offset = address - device->base_address;
    if (offset != 0) {
        return false;
    }
    ctx->register_value = value;
    return true;
}

static void dummyDestroy(MMIODevice *device) {
    if (device == NULL) {
        return;
    }
    free(device->context);
    free(device);
}

static int testRegisterRejectsOverlaps(void) {
    MMIOBus *bus = mmioCreateBus();
    if (bus == NULL) {
        fputs("No se pudo crear bus MMIO\n", stderr);
        return 1;
    }

    DummyDeviceContext *ctx_a = (DummyDeviceContext *)calloc(1, sizeof(DummyDeviceContext));
    DummyDeviceContext *ctx_b = (DummyDeviceContext *)calloc(1, sizeof(DummyDeviceContext));
    MMIODevice *dev_a = mmioCreateDevice("dummy-a", 100, 8, ctx_a, dummyRead, dummyWrite, dummyDestroy);
    MMIODevice *dev_b = mmioCreateDevice("dummy-b", 106, 4, ctx_b, dummyRead, dummyWrite, dummyDestroy);
    if (dev_a == NULL || dev_b == NULL) {
        fputs("No se pudieron crear dispositivos dummy\n", stderr);
        if (dev_a != NULL) {
            dev_a->destroy(dev_a);
        } else {
            free(ctx_a);
        }
        if (dev_b != NULL) {
            dev_b->destroy(dev_b);
        } else {
            free(ctx_b);
        }
        mmioDestroyBus(bus);
        return 1;
    }

    if (!mmioRegisterDevice(bus, dev_a)) {
        fputs("No se pudo registrar dispositivo base\n", stderr);
        dev_b->destroy(dev_b);
        mmioDestroyBus(bus);
        return 1;
    }

    if (mmioRegisterDevice(bus, dev_b)) {
        fputs("El bus MMIO permitio un solapamiento invalido\n", stderr);
        mmioDestroyBus(bus);
        return 1;
    }

    dev_b->destroy(dev_b);
    mmioDestroyBus(bus);
    return 0;
}

static int testKeyboardPlugin(void) {
    MMIOBus *bus = mmioCreateBus();
    MMIODevice *keyboard = mmioCreateKeyboardDevice(MMIO_KEYBOARD_BASE);
    if (bus == NULL || keyboard == NULL) {
        fputs("No se pudo inicializar plugin de teclado\n", stderr);
        if (keyboard != NULL) {
            keyboard->destroy(keyboard);
        }
        mmioDestroyBus(bus);
        return 1;
    }

    if (!mmioRegisterDevice(bus, keyboard)) {
        fputs("No se pudo registrar teclado MMIO\n", stderr);
        keyboard->destroy(keyboard);
        mmioDestroyBus(bus);
        return 1;
    }

    if (!mmioKeyboardSetState(bus, MMIO_KEYBOARD_BASE, 97, 1)) {
        fputs("No se pudo actualizar el estado de teclado\n", stderr);
        mmioDestroyBus(bus);
        return 1;
    }

    int value = 0;
    if (!mmioRead32(bus, MMIO_KEYBOARD_BASE + MMIO_KEYBOARD_STATUS_OFFSET, &value) || value != 1) {
        fputs("Lectura de status de teclado incorrecta\n", stderr);
        mmioDestroyBus(bus);
        return 1;
    }

    if (!mmioRead32(bus, MMIO_KEYBOARD_BASE + MMIO_KEYBOARD_DATA_OFFSET, &value) || value != 97) {
        fputs("Lectura de data de teclado incorrecta\n", stderr);
        mmioDestroyBus(bus);
        return 1;
    }

    if (!mmioWrite32(bus, MMIO_KEYBOARD_BASE + MMIO_KEYBOARD_STATUS_OFFSET, 0)) {
        fputs("No se pudo limpiar status de teclado\n", stderr);
        mmioDestroyBus(bus);
        return 1;
    }

    if (!mmioRead32(bus, MMIO_KEYBOARD_BASE + MMIO_KEYBOARD_STATUS_OFFSET, &value) || value != 0) {
        fputs("Status de teclado no se actualizo tras write\n", stderr);
        mmioDestroyBus(bus);
        return 1;
    }

    mmioDestroyBus(bus);
    return 0;
}

static int testFramebufferPlugin(void) {
    MMIOBus *bus = mmioCreateBus();
    int framebuffer[32] = {0};
    MMIODevice *framebuffer_device = mmioCreateFramebufferDevice(0, framebuffer, 32);
    if (bus == NULL || framebuffer_device == NULL) {
        fputs("No se pudo inicializar plugin de framebuffer\n", stderr);
        if (framebuffer_device != NULL) {
            framebuffer_device->destroy(framebuffer_device);
        }
        mmioDestroyBus(bus);
        return 1;
    }

    if (!mmioRegisterDevice(bus, framebuffer_device)) {
        fputs("No se pudo registrar framebuffer MMIO\n", stderr);
        framebuffer_device->destroy(framebuffer_device);
        mmioDestroyBus(bus);
        return 1;
    }

    framebuffer_dirty = false;
    if (!mmioWrite32(bus, 5, 0x00ABCDEF)) {
        fputs("No se pudo escribir en framebuffer MMIO\n", stderr);
        mmioDestroyBus(bus);
        return 1;
    }

    if (!framebuffer_dirty) {
        fputs("El framebuffer no quedo marcado como dirty tras write\n", stderr);
        mmioDestroyBus(bus);
        return 1;
    }

    int value = 0;
    if (!mmioRead32(bus, 5, &value) || value != 0x00ABCDEF) {
        fputs("Lectura de framebuffer MMIO incorrecta\n", stderr);
        mmioDestroyBus(bus);
        return 1;
    }

    if (mmioRead32(bus, 40, &value)) {
        fputs("Lectura fuera de rango de framebuffer deberia fallar\n", stderr);
        mmioDestroyBus(bus);
        return 1;
    }

    mmioDestroyBus(bus);
    return 0;
}

int main(void) {
    if (testRegisterRejectsOverlaps() != 0) {
        return 1;
    }
    if (testKeyboardPlugin() != 0) {
        return 1;
    }
    if (testFramebufferPlugin() != 0) {
        return 1;
    }

    fputs("ok\n", stdout);
    return 0;
}
