#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

extern int XTestFakeKeyEvent(Display *, unsigned int, Bool, unsigned long);
extern int XTestFakeButtonEvent(Display *, unsigned int, Bool, unsigned long);
extern int XTestFakeMotionEvent(Display *, int, int, int, unsigned long);

static Window find_window(Display *display, const char *match)
{
    Window root = DefaultRootWindow(display);
    Window parent = None;
    Window *children = NULL;
    unsigned int count = 0;
    Window found = None;
    if (!XQueryTree(display, root, &root, &parent, &children, &count)) {
        return found;
    }
    for (unsigned int i = 0; i < count; ++i) {
        XWindowAttributes attributes;
        char *title = NULL;
        if (!XGetWindowAttributes(display, children[i], &attributes)
            || attributes.map_state != IsViewable) {
            continue;
        }
        Atom type = None;
        int format = 0;
        unsigned long length = 0;
        unsigned long remainder = 0;
        unsigned char *utf8 = NULL;
        Atom name = XInternAtom(display, "_NET_WM_NAME", False);
        XGetWindowProperty(display, children[i], name, 0, 1024, False,
                           AnyPropertyType, &type, &format, &length, &remainder, &utf8);
        if (utf8 != NULL && length != 0) {
            title = (char *)utf8;
        } else {
            if (utf8 != NULL) {
                XFree(utf8);
            }
            XFetchName(display, children[i], &title);
        }
        if (title == NULL) {
            if (match == NULL) {
                printf("%lu %d %d %d %d (no title)\n", children[i], attributes.x,
                       attributes.y, attributes.width, attributes.height);
            }
            continue;
        }
        if (match == NULL) {
            printf("%lu %d %d %d %d %s\n", children[i], attributes.x, attributes.y,
                   attributes.width, attributes.height, title);
        } else if (strstr(title, match) != NULL) {
            found = children[i];
        }
        XFree(title);
    }
    if (children != NULL) {
        XFree(children);
    }
    return found;
}

static int send_keys(Display *display, const char *chord)
{
    KeyCode keys[3];
    unsigned int count = 0;
    char name[64];
    if (strlen(chord) >= sizeof(name)) {
        return 2;
    }
    strcpy(name, chord);
    for (char *part = strtok(name, "+"); part != NULL; part = strtok(NULL, "+")) {
        if (count == sizeof(keys) / sizeof(keys[0])) {
            return 2;
        }
        KeyCode key = XKeysymToKeycode(display, XStringToKeysym(part));
        if (key == 0) {
            fprintf(stderr, "Invalid X keysym: %s\n", part);
            return 2;
        }
        keys[count++] = key;
    }
    for (unsigned int i = 0; i < count; ++i) {
        XTestFakeKeyEvent(display, keys[i], True, CurrentTime);
    }
    while (count != 0) {
        XTestFakeKeyEvent(display, keys[--count], False, CurrentTime);
    }
    return 0;
}

static int screenshot(Display *display, Window window, const char *path)
{
    XWindowAttributes attributes;
    if (!XGetWindowAttributes(display, window, &attributes)) {
        return 1;
    }
    XImage *image = XGetImage(display, window, 0, 0, attributes.width,
                              attributes.height, AllPlanes, ZPixmap);
    if (image == NULL) {
        return 1;
    }
    FILE *output = fopen(path, "wb");
    if (output == NULL) {
        XDestroyImage(image);
        return 1;
    }
    fprintf(output, "P6\n%d %d\n255\n", image->width, image->height);
    for (int y = 0; y < image->height; ++y) {
        for (int x = 0; x < image->width; ++x) {
            unsigned long rgb = XGetPixel(image, x, y);
            fputc((rgb >> 16) & 0xff, output);
            fputc((rgb >> 8) & 0xff, output);
            fputc(rgb & 0xff, output);
        }
    }
    XDestroyImage(image);
    return fclose(output) == 0 ? 0 : 1;
}

static int count_red(Display *display, Window window, int x, int y, int width, int height)
{
    XImage *image = XGetImage(display, window, x, y, width, height, AllPlanes, ZPixmap);
    if (image == NULL) {
        return 1;
    }
    int red = 0;
    for (int row = 0; row < height; ++row) {
        for (int column = 0; column < width; ++column) {
            unsigned long rgb = XGetPixel(image, column, row);
            unsigned long r = (rgb >> 16) & 0xff;
            unsigned long g = (rgb >> 8) & 0xff;
            unsigned long b = rgb & 0xff;
            if (r > 120 && r > g + 45 && r > b + 45) {
                ++red;
            }
        }
    }
    XDestroyImage(image);
    printf("%d\n", red);
    return 0;
}

static int ignore_disappeared_window(Display *display, XErrorEvent *event)
{
    (void)display;
    if (event->error_code != BadWindow && event->error_code != BadDrawable) {
        fprintf(stderr, "X11 error %u for request %u\n", event->error_code, event->request_code);
    }
    return 0;
}

int main(int argc, char **argv)
{
    XSetErrorHandler(ignore_disappeared_window);
    Display *display = XOpenDisplay(NULL);
    if (display == NULL) {
        fputs("Cannot open private X display\n", stderr);
        return 2;
    }
    int result = 0;
    if (argc == 1) {
        find_window(display, NULL);
    } else if (argc == 3 && strcmp(argv[1], "--active") == 0) {
        result = send_keys(display, argv[2]);
    } else {
        Window window = find_window(display, argv[1]);
        if (window == None) {
            result = 1;
        } else if (argc == 3) {
            XSetInputFocus(display, window, RevertToParent, CurrentTime);
            result = send_keys(display, argv[2]);
        } else if (argc == 7 && strcmp(argv[2], "red") == 0) {
            result = count_red(display, window, atoi(argv[3]), atoi(argv[4]), atoi(argv[5]), atoi(argv[6]));
        } else if (argc == 4 && strcmp(argv[2], "screenshot") == 0) {
            result = screenshot(display, window, argv[3]);
        } else if (argc == 4) {
            XWindowAttributes attributes;
            if (!XGetWindowAttributes(display, window, &attributes)) {
                result = 1;
            } else {
                int x = attributes.x + atoi(argv[2]);
                int y = attributes.y + atoi(argv[3]);
                XTestFakeMotionEvent(display, DefaultScreen(display), x, y, CurrentTime);
                XTestFakeButtonEvent(display, 1, True, CurrentTime);
                XTestFakeButtonEvent(display, 1, False, CurrentTime);
            }
        }
    }
    XSync(display, False);
    XCloseDisplay(display);
    return result;
}
