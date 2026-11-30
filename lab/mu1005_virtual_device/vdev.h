#ifndef R482_VDEV_H
#define R482_VDEV_H
#include <devctl.h>
#define R482_PATH "/dev/r482-test-i2c"
#define R482_PING __DION(_DCMD_MISC, 0x7e)
#define R482_UNSUPPORTED __DION(_DCMD_MISC, 0x7d)
#endif
