/* MU1005 ingress lifecycle lab, source only.
 * No Bluetooth, OEM calls, authentication, filesystem writes, or network.
 * The callback is a future adapter boundary, not an implemented car endpoint.
 * The executable below only drives local fixtures; do not install on a car.
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

enum event_kind { POLL, REQUEST, DISCONNECT };
enum state { WAITING, HANDED_OFF, STOPPED };
enum outcome { IDLE, TEST_HANDOFF_OK, IGNORE, HALTED };
struct event { enum event_kind kind; uint32_t session; };
typedef bool (*handoff_fn)(void *context, uint32_t session);
struct ingress {
    enum state state;
    uint32_t active;
    handoff_fn handoff;
    void *context;
};
static struct ingress init(handoff_fn handoff, void *context) {
    struct ingress result = {WAITING, 0, handoff, context};
    return result;
}
static enum outcome stop(struct ingress *in) {
    in->state = STOPPED;
    in->active = 0;
    return HALTED;
}
static enum outcome step(struct ingress *in, struct event ev) {
    if (in->state == STOPPED) return HALTED;
    switch (ev.kind) {
    case POLL:
        return ev.session == 0 ? IDLE : stop(in);
    case DISCONNECT:
        if (!ev.session) return stop(in);
        if (in->state != HANDED_OFF || ev.session != in->active) return IGNORE;
        in->active = 0;
        in->state = WAITING;
        return IDLE;
    case REQUEST:
        if (!ev.session) return stop(in);
        if (in->state == HANDED_OFF) return IGNORE;
        if (!in->handoff || !in->handoff(in->context, ev.session)) return stop(in);
        in->active = ev.session;
        in->state = HANDED_OFF;
        return TEST_HANDOFF_OK;
    default:
        return stop(in);
    }
}
/* From here down: local test inputs only. */
struct fixture { bool accept; unsigned calls; uint32_t last; };
static bool fixture_handoff(void *opaque, uint32_t session) {
    struct fixture *f = opaque;
    ++f->calls;
    f->last = session;
    return f->accept;
}
#define CHECK(condition) do { if (!(condition)) { \
    fprintf(stderr, "fixture failed at line %d\n", __LINE__); return 1; \
} } while (0)
#define EVENT(kind, session) ((struct event){kind, session})
static int test_idle(void) {
    struct fixture f = {true, 0, 0};
    struct ingress in = init(fixture_handoff, &f);
    CHECK(step(&in, EVENT(POLL, 0)) == IDLE && in.state == WAITING && !f.calls);
    return 0;
}
static int test_no_adapter(void) {
    struct ingress in = init(NULL, NULL);
    CHECK(step(&in, EVENT(POLL, 0)) == IDLE);
    CHECK(step(&in, EVENT(REQUEST, 7)) == HALTED && !in.active && in.state == STOPPED);
    return 0;
}
static int test_handoff(void) {
    struct fixture f = {true, 0, 0};
    struct ingress in = init(fixture_handoff, &f);
    CHECK(step(&in, EVENT(REQUEST, 7)) == TEST_HANDOFF_OK);
    CHECK(f.calls == 1 && f.last == 7 && in.state == HANDED_OFF && in.active == 7);
    return 0;
}
static int test_duplicates(void) {
    struct fixture f = {true, 0, 0};
    struct ingress in = init(fixture_handoff, &f);
    CHECK(step(&in, EVENT(REQUEST, 7)) == TEST_HANDOFF_OK);
    CHECK(step(&in, EVENT(REQUEST, 7)) == IGNORE);
    CHECK(step(&in, EVENT(REQUEST, 8)) == IGNORE && f.calls == 1 && in.active == 7);
    return 0;
}
static int test_reconnect(void) {
    struct fixture f = {true, 0, 0};
    struct ingress in = init(fixture_handoff, &f);
    CHECK(step(&in, EVENT(REQUEST, 7)) == TEST_HANDOFF_OK);
    CHECK(step(&in, EVENT(DISCONNECT, 8)) == IGNORE && in.active == 7);
    CHECK(step(&in, EVENT(DISCONNECT, 7)) == IDLE && !in.active);
    CHECK(step(&in, EVENT(REQUEST, 8)) == TEST_HANDOFF_OK && f.calls == 2 && f.last == 8);
    return 0;
}
static int test_handoff_failure(void) {
    struct fixture f = {false, 0, 0};
    struct ingress in = init(fixture_handoff, &f);
    CHECK(step(&in, EVENT(REQUEST, 7)) == HALTED && !in.active);
    f.accept = true;
    CHECK(step(&in, EVENT(REQUEST, 8)) == HALTED && f.calls == 1 && in.state == STOPPED);
    return 0;
}
static int test_bad_event(void) {
    struct fixture f = {true, 0, 0};
    struct ingress in = init(fixture_handoff, &f);
    CHECK(step(&in, EVENT((enum event_kind)99, 7)) == HALTED && !f.calls);
    return 0;
}
static int test_missing_session(void) {
    struct fixture f = {true, 0, 0};
    struct ingress in = init(fixture_handoff, &f);
    CHECK(step(&in, EVENT(REQUEST, 0)) == HALTED && !f.calls);
    return 0;
}
int main(int argc, char **argv) {
    struct ingress in = init(NULL, NULL);
    static const struct { const char *name; int (*run)(void); } tests[] = {
        {"idle",test_idle},{"no-adapter",test_no_adapter},{"handoff",test_handoff},
        {"duplicates",test_duplicates},{"reconnect",test_reconnect},
        {"handoff-failure",test_handoff_failure},{"bad-event",test_bad_event},
        {"missing-session",test_missing_session}
    };
    size_t i;
    if (argc == 1 && step(&in, EVENT(POLL, 0)) == IDLE) {
        puts("WAITING: no MU1005 Bluetooth adapter; not connected");
        return 0;
    }
    if (argc == 3 && strcmp(argv[1], "--fixture") == 0) {
        for (i = 0; i < sizeof(tests)/sizeof(tests[0]); ++i) {
            if (strcmp(argv[2], tests[i].name) == 0) {
                int rc = tests[i].run();
                if (rc == 0) printf("FIXTURE_OK %s; no real phone\n", tests[i].name);
                return rc;
            }
        }
    }
    fputs("Usage: mu1005-ingress-lab [--fixture <case>]\n", stderr);
    return 2;
}
