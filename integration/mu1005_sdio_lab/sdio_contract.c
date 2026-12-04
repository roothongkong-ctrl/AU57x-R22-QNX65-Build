/* MU1005 read-only SDIO adapter contract, no production backend.
 * From scratch. No Linux driver code, register map, probing or vehicle I/O.
 * A future adapter must use a documented QNX client API. The claim callback
 * means permission to read an identity, never exclusive/hardware takeover.
 */
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
enum verdict { NO_BACKEND, BUS_NOT_GRANTED, IDENTITY_READ_FAILED, WRONG_DEVICE, FIXTURE_MATCH };
enum radio { RADIO_UNKNOWN, RADIO_MARVELL_8787 };
struct backend {
    void *context;
    bool (*begin_readonly)(void *);
    bool (*read_family)(void *, enum radio *);
    void (*end_readonly)(void *);
};
static enum verdict assess(const struct backend *b) {
    enum radio r = RADIO_UNKNOWN;
    bool read_ok;
    if (!b || !b->begin_readonly || !b->read_family || !b->end_readonly) return NO_BACKEND;
    if (!b->begin_readonly(b->context)) return BUS_NOT_GRANTED;
    read_ok=b->read_family(b->context,&r);
    b->end_readonly(b->context);
    if (!read_ok) return IDENTITY_READ_FAILED;
    return r==RADIO_MARVELL_8787 ? FIXTURE_MATCH : WRONG_DEVICE;
}
/* Test callbacks. Compiled lab is never a ready-to-install driver. */
struct fake { bool grant, readable; enum radio chip; unsigned grants, reads, ends; };
static bool grant(void *p) { struct fake *f=p; ++f->grants; return f->grant; }
static bool family(void *p, enum radio *r) { struct fake *f=p; ++f->reads; *r=f->chip; return f->readable; }
static void end(void *p) { struct fake *f=p; ++f->ends; }
int main(int argc,char **argv) {
    struct fake f;
    const struct backend b={&f,grant,family,end};
    const struct backend incomplete={&f,grant,family,NULL};
    if (argc==1) { puts("DISABLED: no QNX SDIO backend"); return assess(NULL)!=NO_BACKEND; }
    if (argc!=2 || strcmp(argv[1],"--fixtures")) return 2;
    f=(struct fake){true,true,RADIO_MARVELL_8787,0,0,0};
    if(assess(&incomplete)!=NO_BACKEND || f.grants || f.reads || f.ends) return 1;
    puts("SDIO_CASE no-backend-no-access");
    f=(struct fake){false,true,RADIO_MARVELL_8787,0,0,0};
    if(assess(&b)!=BUS_NOT_GRANTED || f.grants!=1 || f.reads || f.ends) return 1;
    puts("SDIO_CASE backend-denial-does-not-touch-device");
    f=(struct fake){true,false,RADIO_MARVELL_8787,0,0,0};
    if(assess(&b)!=IDENTITY_READ_FAILED || f.ends!=1) return 1;
    puts("SDIO_CASE read-failure-releases");
    f=(struct fake){true,true,RADIO_UNKNOWN,0,0,0};
    if(assess(&b)!=WRONG_DEVICE || f.ends!=1) return 1;
    puts("SDIO_CASE rejects-wrong-family");
    f=(struct fake){true,true,RADIO_MARVELL_8787,0,0,0};
    if(assess(&b)!=FIXTURE_MATCH || f.grants!=1 || f.reads!=1 || f.ends!=1) return 1;
    puts("SDIO_CASE fixture-family-match-readonly");
    puts("MU1005_SDIO_CONTRACT_PASS fixtures=5 real_hardware=false");
    return 0;
}
