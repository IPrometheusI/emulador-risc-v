#include "core.h"

typedef struct {
    MMIODevice **devices;
    size_t count;
    size_t capacity;
} MMIOBusStorage;

typedef struct {
    int pressed_key;
    int key_status;
} KeyboardContext;

typedef struct {
    int *framebuffer;
    int framebuffer_size;
} FramebufferContext;

static bool deviceHasValidRange(const MMIODevice *device) {
    return device != NULL && device->size > 0;
}

static bool addressInDeviceRange(const MMIODevice *device, int address) {
    if (!deviceHasValidRange(device)) {
        return false;
    }

    int64_t start = (int64_t)device->base_address;
    int64_t end = start + (int64_t)device->size - 1;
    int64_t candidate = (int64_t)address;
    return candidate >= start && candidate <= end;
}

static bool deviceRangesOverlap(const MMIODevice *left, const MMIODevice *right) {
    if (!deviceHasValidRange(left) || !deviceHasValidRange(right)) {
        return false;
    }

    int64_t left_start = (int64_t)left->base_address;
    int64_t left_end = left_start + (int64_t)left->size - 1;
    int64_t right_start = (int64_t)right->base_address;
    int64_t right_end = right_start + (int64_t)right->size - 1;

    return left_start <= right_end && right_start <= left_end;
}

static MMIOBusStorage *busStorage(MMIOBus *bus) {
    return (MMIOBusStorage *)bus;
}

MMIOBus *mmioCreateBus(void) {
    MMIOBusStorage *storage = (MMIOBusStorage *)calloc(1, sizeof(MMIOBusStorage));
    if (storage == NULL) {
        return NULL;
    }
    return (MMIOBus *)storage;
}

void mmioDestroyBus(MMIOBus *bus) {
    if (bus == NULL) {
        return;
    }

    MMIOBusStorage *storage = busStorage(bus);
    for (size_t i = 0; i < storage->count; ++i) {
        MMIODevice *device = storage->devices[i];
        if (device == NULL) {
            continue;
        }

        if (device->destroy != NULL) {
            device->destroy(device);
            continue;
        }

        free(device);
    }

    free(storage->devices);
    free(storage);
}

MMIODevice *mmioCreateDevice(const char *name, int base_address, int size, void *context, MMIOReadHandler read_handler, MMIOWriteHandler write_handler, MMIODestroyHandler destroy_handler) {
    if (name == NULL || size <= 0) {
        return NULL;
    }

    MMIODevice *device = (MMIODevice *)calloc(1, sizeof(MMIODevice));
    if (device == NULL) {
        return NULL;
    }

    device->name = name;
    device->base_address = base_address;
    device->size = size;
    device->context = context;
    device->read = read_handler;
    device->write = write_handler;
    device->destroy = destroy_handler;
    return device;
}

bool mmioRegisterDevice(MMIOBus *bus, MMIODevice *device) {
    if (bus == NULL || device == NULL || !deviceHasValidRange(device)) {
        return false;
    }

    MMIOBusStorage *storage = busStorage(bus);
    for (size_t i = 0; i < storage->count; ++i) {
        if (deviceRangesOverlap(storage->devices[i], device)) {
            return false;
        }
    }

    if (storage->count == storage->capacity) {
        size_t next_capacity = (storage->capacity == 0) ? 4 : storage->capacity * 2;
        MMIODevice **next_devices = (MMIODevice **)realloc(storage->devices, next_capacity * sizeof(MMIODevice *));
        if (next_devices == NULL) {
            return false;
        }
        storage->devices = next_devices;
        storage->capacity = next_capacity;
    }

    storage->devices[storage->count] = device;
    storage->count++;
    return true;
}

static MMIODevice *findDeviceByAddress(MMIOBus *bus, int address) {
    if (bus == NULL) {
        return NULL;
    }

    MMIOBusStorage *storage = busStorage(bus);
    for (size_t i = 0; i < storage->count; ++i) {
        MMIODevice *device = storage->devices[i];
        if (addressInDeviceRange(device, address)) {
            return device;
        }
    }
    return NULL;
}

static MMIODevice *findDeviceByBase(MMIOBus *bus, int base_address) {
    if (bus == NULL) {
        return NULL;
    }

    MMIOBusStorage *storage = busStorage(bus);
    for (size_t i = 0; i < storage->count; ++i) {
        MMIODevice *device = storage->devices[i];
        if (device != NULL && device->base_address == base_address) {
            return device;
        }
    }
    return NULL;
}

bool mmioRead32(MMIOBus *bus, int address, int *out_value) {
    if (bus == NULL || out_value == NULL) {
        return false;
    }

    MMIODevice *device = findDeviceByAddress(bus, address);
    if (device == NULL || device->read == NULL) {
        return false;
    }

    return device->read(device, address, out_value);
}

bool mmioWrite32(MMIOBus *bus, int address, int value) {
    if (bus == NULL) {
        return false;
    }

    MMIODevice *device = findDeviceByAddress(bus, address);
    if (device == NULL || device->write == NULL) {
        return false;
    }

    return device->write(device, address, value);
}

static bool keyboardRead(MMIODevice *device, int address, int *out_value) {
    if (device == NULL || out_value == NULL || device->context == NULL) {
        return false;
    }

    KeyboardContext *ctx = (KeyboardContext *)device->context;
    int offset = address - device->base_address;

    if (offset == MMIO_KEYBOARD_STATUS_OFFSET) {
        *out_value = ctx->key_status;
        return true;
    }

    if (offset == MMIO_KEYBOARD_DATA_OFFSET) {
        *out_value = ctx->pressed_key;
        return true;
    }

    return false;
}

static bool keyboardWrite(MMIODevice *device, int address, int value) {
    if (device == NULL || device->context == NULL) {
        return false;
    }

    KeyboardContext *ctx = (KeyboardContext *)device->context;
    int offset = address - device->base_address;

    if (offset == MMIO_KEYBOARD_STATUS_OFFSET) {
        ctx->key_status = value;
        return true;
    }

    if (offset == MMIO_KEYBOARD_DATA_OFFSET) {
        ctx->pressed_key = value;
        return true;
    }

    return false;
}

static void keyboardDestroy(MMIODevice *device) {
    if (device == NULL) {
        return;
    }

    free(device->context);
    free(device);
}

MMIODevice *mmioCreateKeyboardDevice(int base_address) {
    KeyboardContext *ctx = (KeyboardContext *)calloc(1, sizeof(KeyboardContext));
    if (ctx == NULL) {
        return NULL;
    }

    MMIODevice *device = mmioCreateDevice("keyboard", base_address, 8, ctx, keyboardRead, keyboardWrite, keyboardDestroy);
    if (device == NULL) {
        free(ctx);
        return NULL;
    }

    return device;
}

bool mmioKeyboardSetState(MMIOBus *bus, int base_address, int pressed_key_value, int key_status_value) {
    MMIODevice *device = findDeviceByBase(bus, base_address);
    if (device == NULL || device->context == NULL || strcmp(device->name, "keyboard") != 0) {
        return false;
    }

    KeyboardContext *ctx = (KeyboardContext *)device->context;
    ctx->pressed_key = pressed_key_value;
    ctx->key_status = key_status_value;
    return true;
}

static bool framebufferRead(MMIODevice *device, int address, int *out_value) {
    if (device == NULL || out_value == NULL || device->context == NULL) {
        return false;
    }

    FramebufferContext *ctx = (FramebufferContext *)device->context;
    int offset = address - device->base_address;
    if (offset < 0 || offset >= ctx->framebuffer_size) {
        return false;
    }

    *out_value = ctx->framebuffer[offset];
    return true;
}

static bool framebufferWrite(MMIODevice *device, int address, int value) {
    if (device == NULL || device->context == NULL) {
        return false;
    }

    FramebufferContext *ctx = (FramebufferContext *)device->context;
    int offset = address - device->base_address;
    if (offset < 0 || offset >= ctx->framebuffer_size) {
        return false;
    }

    ctx->framebuffer[offset] = value;
    framebuffer_dirty = true;
    return true;
}

static void framebufferDestroy(MMIODevice *device) {
    if (device == NULL) {
        return;
    }

    free(device->context);
    free(device);
}

MMIODevice *mmioCreateFramebufferDevice(int base_address, int *framebuffer, int framebuffer_size) {
    if (framebuffer == NULL || framebuffer_size <= 0) {
        return NULL;
    }

    FramebufferContext *ctx = (FramebufferContext *)calloc(1, sizeof(FramebufferContext));
    if (ctx == NULL) {
        return NULL;
    }

    ctx->framebuffer = framebuffer;
    ctx->framebuffer_size = framebuffer_size;

    MMIODevice *device = mmioCreateDevice("framebuffer", base_address, framebuffer_size, ctx, framebufferRead, framebufferWrite, framebufferDestroy);
    if (device == NULL) {
        free(ctx);
        return NULL;
    }

    return device;
}
