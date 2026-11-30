"""Add an opt-in version-register-only probe to the pinned SH7785 evaluation board.
Not a complete Audi FPGA device; unknown selectors are logged, no IRQ emulation.
"""
from pathlib import Path
import sys
p=Path(sys.argv[1])/"hw/sh4/sh7785lcr.c"
s=p.read_text()
anchor="static void sh7785lcr_init(MachineState *machine)"
assert s.count(anchor)==1
code=r'''
/* K0384 lab only: measured selector protocol, no IRQ status/mask/ack model. */
typedef struct K0384VersionProbe {
    MemoryRegion reg;
    MemoryRegion alias;
    uint8_t selector;
} K0384VersionProbe;

static uint64_t k0384_version_read(void *opaque, hwaddr addr, unsigned size)
{
    K0384VersionProbe *p = opaque;
    const uint8_t values[] = {33, 2, 1, 0};
    /* Selector order confirmed from original startup: selector 8 -> Lines,
     * selector 15 -> ILVL. Values independently corroborated by real MMI3G logs.
     * These report capabilities only, not a working IRQ controller.
     */
    if (p->selector == 8 || p->selector == 15) {
        uint8_t value = p->selector == 8 ? 255 : 7;
        fprintf(stderr, "K0384_FPGA_CAPABILITY_READ selector=%u value=%u\n",
                p->selector, value);
        return value;
    }
    if (p->selector >= sizeof(values)) {
        fprintf(stderr, "K0384_FPGA_UNKNOWN_SELECTOR %u\n", p->selector);
        return 0xff;
    }
    fprintf(stderr, "K0384_FPGA_VERSION_READ selector=%u value=%u\n",
            p->selector, values[p->selector]);
    return values[p->selector];
}

static void k0384_version_write(void *opaque, hwaddr addr,
                                uint64_t value, unsigned size)
{
    K0384VersionProbe *p = opaque;
    p->selector = value & 0xff;
    fprintf(stderr, "K0384_FPGA_VERSION_WRITE selector=%u\n", p->selector);
}

static const MemoryRegionOps k0384_version_ops = {
    .read = k0384_version_read,
    .write = k0384_version_write,
    .endianness = DEVICE_NATIVE_ENDIAN,
    .valid.min_access_size = 1,
    .valid.max_access_size = 1,
    .impl.min_access_size = 1,
    .impl.max_access_size = 1,
};

static void k0384_version_probe_init(MemoryRegion *sysmem)
{
    K0384VersionProbe *p;
    if (g_strcmp0(g_getenv("K0384_FPGA_VERSION_PROBE"), "1") != 0) {
        return;
    }
    p = g_new0(K0384VersionProbe, 1);
    memory_region_init_io(&p->reg, NULL, &k0384_version_ops, p,
                          "k0384-fpga-version-probe", 1);
    memory_region_add_subregion_overlap(sysmem, 0xfd002000, &p->reg, 20);
    memory_region_init_alias(&p->alias, NULL, "k0384-fpga-version-a7",
                             &p->reg, 0, 1);
    memory_region_add_subregion_overlap(sysmem, 0x1d002000, &p->alias, 20);
    fprintf(stderr, "K0384_FPGA_VERSION_ONLY: IRQ device not implemented\n");
}

'''
s=s.replace(anchor,code+anchor)
a="s->soc = sh7785_init(s->cpu, sysmem, PCLK_HZ, 1);"
assert s.count(a)==1
s=s.replace(a,a+"\n    k0384_version_probe_init(sysmem);")
p.write_text(s)
