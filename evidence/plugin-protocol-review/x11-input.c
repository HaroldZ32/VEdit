#include <X11/Xlib.h>
#include <X11/keysym.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern int XTestFakeKeyEvent(Display *, unsigned int, Bool, unsigned long);
extern int XTestFakeButtonEvent(Display *, unsigned int, Bool, unsigned long);
extern int XTestFakeMotionEvent(Display *, int, int, int, unsigned long);

static int key(Display *display, const char *name, Bool press) {
    KeyCode code = XKeysymToKeycode(display, XStringToKeysym(name));
    return code != 0 && XTestFakeKeyEvent(display, code, press, CurrentTime);
}

static int chord(Display *display, int count, char **keys) {
    for (int i = 0; i < count; ++i) {
        if (XKeysymToKeycode(display, XStringToKeysym(keys[i])) == 0) {
            fprintf(stderr, "Unrecognized X11 key %s\n", keys[i]);
            return 0;
        }
    }
    int ok = 1;
    for (int i = 0; i < count; ++i) {
        ok = key(display, keys[i], True) && ok;
    }
    for (int i = count - 1; i >= 0; --i) {
        ok = key(display, keys[i], False) && ok;
    }
    return ok;
}

static Window main_window(Display *display, Atom delete_window) {
    Window root = DefaultRootWindow(display);
    Window parent;
    Window *children = NULL;
    unsigned int count;
    if (!XQueryTree(display, root, &root, &parent, &children, &count)) {
        return None;
    }
    Window result = None;
    while (count > 0 && result == None) {
        Window candidate = children[--count];
        XWindowAttributes attributes;
        if (!XGetWindowAttributes(display, candidate, &attributes)
            || attributes.map_state != IsViewable) {
            continue;
        }
        Atom *protocols = NULL;
        int protocol_count;
        if (XGetWMProtocols(display, candidate, &protocols, &protocol_count)) {
            for (int i = 0; i < protocol_count; ++i) {
                if (protocols[i] == delete_window) {
                    result = candidate;
                }
            }
            XFree(protocols);
        }
    }
    if (children != NULL) {
        XFree(children);
    }
    return result;
}

int main(int argc, char **argv) {
    if (argc < 2) {
        fputs("Usage: x11-input focus | close | key KEY [KEY...] | click X Y\n", stderr);
        return 2;
    }
    Display *display = XOpenDisplay(NULL);
    if (display == NULL) {
        fputs("Unable to connect to X11\n", stderr);
        return 2;
    }
    int ok = 0;
    if (strcmp(argv[1], "key") == 0 && argc >= 3) {
        ok = chord(display, argc - 2, argv + 2);
    } else if ((strcmp(argv[1], "focus") == 0 || strcmp(argv[1], "close") == 0) && argc == 2) {
        Atom delete_window = XInternAtom(display, "WM_DELETE_WINDOW", False);
        Window window = main_window(display, delete_window);
        if (window != None && strcmp(argv[1], "focus") == 0) {
            ok = XSetInputFocus(display, window, RevertToParent, CurrentTime);
        } else if (window != None) {
            XEvent event = {0};
            event.xclient.type = ClientMessage;
            event.xclient.window = window;
            event.xclient.message_type = XInternAtom(display, "WM_PROTOCOLS", False);
            event.xclient.format = 32;
            event.xclient.data.l[0] = (long)delete_window;
            event.xclient.data.l[1] = CurrentTime;
            ok = XSendEvent(display, window, False, NoEventMask, &event);
        }
    } else if (strcmp(argv[1], "click") == 0 && argc == 4) {
        int x = atoi(argv[2]);
        int y = atoi(argv[3]);
        ok = XTestFakeMotionEvent(display, DefaultScreen(display), x, y, CurrentTime)
            && XTestFakeButtonEvent(display, 1, True, CurrentTime)
            && XTestFakeButtonEvent(display, 1, False, CurrentTime);
    }
    XSync(display, False);
    XCloseDisplay(display);
    return ok ? 0 : 1;
}
