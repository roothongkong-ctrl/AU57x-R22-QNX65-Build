"""Apply narrowly scoped candidate fixes to pinned GPL upstream source.
Unknown OEM capability values remain unsupported; this is not an install module."""
from pathlib import Path
import sys
s=Path(sys.argv[1]).read_text()
def change(a,b):
    global s
    if s.count(a)!=1:raise ValueError("upstream drift: "+a)
    s=s.replace(a,b,1)
change("if (!self)\n        return EINVAL;\n\n    memset(path", "if (!self)\n        return EINVAL;\n    if (self->private_words[BT_PRIV_READY_INDEX])\n        return EBUSY;\n\n    memset(path")
change("    (void)out_value;\n    return 0;\n}", "    (void)out_value;\n    /* Unknown OEM capability semantics: never report unwritten data as success. */\n    return ENOTSUP;\n}")
change('            const char *value = item + 5;', '            const char *value = item + 5;\n            if (have_path) { rc = EINVAL; goto out; }')
change('            rc = decode_link_params(item + 11, link_params);','            if (have_link) { rc = EINVAL; goto out; }\n            rc = decode_link_params(item + 11, link_params);')
change('            if (n == 0 || n >= path_cap)\n                goto out;', '            if (n == 0 || n >= path_cap) { rc = EINVAL; goto out; }')
change('    fd = open(path, O_RDWR);','    fd = open(path, O_RDWR | O_NOCTTY);')
change('    self->private_words[BT_PRIV_FD_INDEX] = (uint32_t)fd;', '    if (fcntl(fd, F_SETFD, FD_CLOEXEC) < 0) { rc = errno; close(fd); return rc; }\n    self->private_words[BT_PRIV_FD_INDEX] = (uint32_t)fd;')
s+="""
/* Explicit owner-only teardown candidate, not an inferred OEM callback slot.
 * Caller must first serialize and drain all data_send/data_recv operations. */
__attribute__((visibility("default")))
int mu1005_btstream_close_serialized(void)
{
    if (!bt_transport.private_words[BT_PRIV_READY_INDEX])
        return 0;
    int fd = (int)bt_transport.private_words[BT_PRIV_FD_INDEX];
    memset(bt_transport.private_words, 0, sizeof(bt_transport.private_words));
    return close(fd) == 0 ? 0 : (errno ? errno : EIO);
}
"""
Path(sys.argv[2]).write_text(s)
