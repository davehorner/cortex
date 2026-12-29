/* Opt-in ALSA sequencer output subset for midir. Never preload globally. */
#include <alsa/asoundlib.h>
#include <fluidsynth.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

#define DEST 128
#define SELF 129
#define SOCKET_PATH "/tmp/.cortex-desktop/midi.sock"
#ifndef MIDI_CLI
static const char *target(void) { return getenv("CORTEX_MIDI_PORT"); }
static const char *label(void) { return target() ? "Android MIDI" : "Cortex FluidSynth"; }

#endif

/* One command line, then one status byte (0 = ready) and raw MIDI bytes. */
static int bridge(const char *cmd) {
    struct sockaddr_un addr = {.sun_family = AF_UNIX, .sun_path = SOCKET_PATH};
    int fd = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
    if (fd < 0) return -errno;
    struct timeval timeout = { .tv_sec = 6 };
    setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof timeout);
    unsigned char status;
    if (connect(fd, (struct sockaddr *)&addr, sizeof addr) ||
        send(fd, cmd, strlen(cmd), MSG_NOSIGNAL) != (ssize_t)strlen(cmd) ||
        recv(fd, &status, 1, 0) != 1 || status) {
        close(fd);
        return -ENODEV;
    }
    timeout.tv_sec = 0;
    setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof timeout);
    return fd;
}

#ifdef MIDI_CLI
int main(int argc, char **argv) {
    char cmd[96], buf[1024];
    if (argc == 1) puts("synth  Cortex FluidSynth (default)");
    else if (argc != 2 || strlen(argv[1]) > 64) return 2;
    snprintf(cmd, sizeof cmd, "IN %s\n", argc == 2 ? argv[1] : "");
    int fd = bridge(argc == 1 ? "LIST\n" : cmd);
    if (fd < 0) {
        fprintf(stderr, "Android MIDI service or requested port unavailable\n");
        return argc == 1 ? 0 : 1;
    }
    ssize_t n;
    while ((n = read(fd, buf, sizeof buf)) > 0) {
        if (argc == 1) fwrite(buf, 1, n, stdout);
        else {
            for (int i = 0; i < n; ++i) printf("%02x ", (unsigned char)buf[i]);
            puts("");
        }
        fflush(stdout);
    }
    close(fd);
    return n < 0;
}
#else
struct _snd_seq {
    fluid_settings_t *settings;
    fluid_synth_t *synth;
    fluid_audio_driver_t *audio;
    snd_midi_event_t *decoder;
    int fd;
};

static void disconnect_output(snd_seq_t *s) {
    if (s->fd >= 0) close(s->fd);
    if (s->decoder) snd_midi_event_free(s->decoder);
    if (s->audio) delete_fluid_audio_driver(s->audio);
    if (s->synth) delete_fluid_synth(s->synth);
    if (s->settings) delete_fluid_settings(s->settings);
    *s = (snd_seq_t){ .fd = -1 };
}

int snd_seq_open(snd_seq_t **out, const char *name, int streams, int mode) {
    if (streams != SND_SEQ_OPEN_OUTPUT) return -ENOTSUP;
    *out = calloc(1, sizeof **out);
    if (!*out) return -ENOMEM;
    (*out)->fd = -1;
    return 0;
}
int snd_seq_close(snd_seq_t *s) { disconnect_output(s); free(s); return 0; }
int snd_seq_client_id(snd_seq_t *s) { return SELF; }
int snd_seq_set_client_name(snd_seq_t *s, const char *n) { return 0; }
int snd_seq_create_simple_port(snd_seq_t *s, const char *n, unsigned int caps, unsigned int type) { return 0; }
int snd_seq_delete_port(snd_seq_t *s, int port) { return 0; }
int snd_seq_drain_output(snd_seq_t *s) { return 0; }

int snd_seq_get_any_client_info(snd_seq_t *s, int id, snd_seq_client_info_t *i) {
    if (id != DEST) return -ENOENT;
    snd_seq_client_info_set_client(i, id);
    snd_seq_client_info_set_name(i, label());
    return 0;
}
int snd_seq_query_next_client(snd_seq_t *s, snd_seq_client_info_t *i) {
    if (snd_seq_client_info_get_client(i) >= DEST) return -ENOENT;
    return snd_seq_get_any_client_info(s, DEST, i);
}
int snd_seq_get_any_port_info(snd_seq_t *s, int id, int port, snd_seq_port_info_t *i) {
    if (id != DEST || port != 0) return -ENOENT;
    snd_seq_port_info_set_client(i, id);
    snd_seq_port_info_set_port(i, port);
    snd_seq_port_info_set_name(i, label());
    snd_seq_port_info_set_capability(i, SND_SEQ_PORT_CAP_WRITE | SND_SEQ_PORT_CAP_SUBS_WRITE);
    snd_seq_port_info_set_type(i, SND_SEQ_PORT_TYPE_MIDI_GENERIC | SND_SEQ_PORT_TYPE_APPLICATION);
    return 0;
}
int snd_seq_query_next_port(snd_seq_t *s, snd_seq_port_info_t *i) {
    int previous = snd_seq_port_info_get_port(i);
    if (previous != -1 && previous != 255) return -ENOENT;
    return snd_seq_get_any_port_info(s, snd_seq_port_info_get_client(i), 0, i);
}
int snd_seq_subscribe_port(snd_seq_t *s, snd_seq_port_subscribe_t *sub) {
    const snd_seq_addr_t *dest = snd_seq_port_subscribe_get_dest(sub);
    if (dest->client != DEST || dest->port) return -ENOENT;
    if (s->settings || s->fd >= 0) return -EBUSY;
    if (target()) {
        char cmd[96];
        snprintf(cmd, sizeof cmd, "OUT %.64s\n", target());
        s->fd = bridge(cmd);
        if (s->fd < 0) return s->fd;
        if (snd_midi_event_new(0, &s->decoder) < 0) goto fail;
        snd_midi_event_no_status(s->decoder, 1);
        return 0;
    }
    const char *sf = getenv("CORTEX_MIDI_SF2");
    s->settings = new_fluid_settings();
    if (!s->settings) goto fail;
    fluid_settings_setstr(s->settings, "audio.driver", "pulseaudio");
    fluid_settings_setnum(s->settings, "synth.sample-rate", 44100);
    fluid_settings_setint(s->settings, "synth.cpu-cores", 1);
    s->synth = new_fluid_synth(s->settings);
    if (!s->synth || fluid_synth_sfload(s->synth, sf ? sf : "/usr/share/sounds/sf2/TimGM6mb.sf2", 1) < 0) goto fail;
    s->audio = new_fluid_audio_driver(s->settings, s->synth);
    if (s->audio) return 0;
fail:
    disconnect_output(s);
    return -EIO;
}
int snd_seq_unsubscribe_port(snd_seq_t *s, snd_seq_port_subscribe_t *sub) {
    disconnect_output(s);
    return 0;
}
int snd_seq_event_output_direct(snd_seq_t *s, snd_seq_event_t *e) {
    if (s->fd >= 0) {
        unsigned char data[16];
        const void *p = data;
        long n;
        if (e->type == SND_SEQ_EVENT_SYSEX) {
            p = e->data.ext.ptr;
            n = e->data.ext.len;
        } else n = snd_midi_event_decode(s->decoder, data, sizeof data, e);
        if (n <= 0) return -ENOTSUP;
        while (n > 0) {
            ssize_t k = send(s->fd, p, n, MSG_NOSIGNAL);
            if (k <= 0) return -EIO;
            p = (const char *)p + k;
            n -= k;
        }
        return sizeof *e;
    }
    fluid_synth_t *f = s->synth;
    if (!f) return -ENOTCONN;
    snd_seq_ev_note_t n = e->data.note;
    snd_seq_ev_ctrl_t c = e->data.control;
    switch (e->type) {
    case SND_SEQ_EVENT_NOTEON:
        if (n.velocity) { fluid_synth_noteon(f,n.channel,n.note,n.velocity); break; }
        /* fall through */
    case SND_SEQ_EVENT_NOTEOFF: fluid_synth_noteoff(f,n.channel,n.note); break;
    case SND_SEQ_EVENT_KEYPRESS: fluid_synth_key_pressure(f,n.channel,n.note,n.velocity); break;
    case SND_SEQ_EVENT_CHANPRESS: fluid_synth_channel_pressure(f,c.channel,c.value); break;
    case SND_SEQ_EVENT_CONTROLLER: fluid_synth_cc(f,c.channel,c.param,c.value); break;
    case SND_SEQ_EVENT_PGMCHANGE: fluid_synth_program_change(f,c.channel,c.value); break;
    case SND_SEQ_EVENT_PITCHBEND: fluid_synth_pitch_bend(f,c.channel,c.value+8192); break;
    case SND_SEQ_EVENT_RESET: fluid_synth_system_reset(f); break;
    case SND_SEQ_EVENT_SYSEX:
        if (e->data.ext.len < 2) return -EINVAL;
        fluid_synth_sysex(f, (char *)e->data.ext.ptr+1, e->data.ext.len-2, NULL,NULL,NULL,0);
        break;
    default: return -ENOTSUP;
    }
    return sizeof *e;
}
#endif
