#define EGL_EGL_PROTOTYPES 1
#define EGL_EGLEXT_PROTOTYPES 1

#include <dlfcn.h>

#include <EGL/egl.h>
#include <EGL/eglext.h>

EGLint eglClientWaitSync (EGLDisplay dpy, EGLSync sync, EGLint flags, EGLTime timeout)
{
        PFNEGLCLIENTWAITSYNCKHRPROC fn = dlsym(NULL, "eglClientWaitSyncKHR");
        return fn(dpy, sync, flags, timeout);
}

EGLBoolean eglWaitSync (EGLDisplay dpy, EGLSync sync, EGLint flags)
{
        PFNEGLWAITSYNCKHRPROC fn = dlsym(NULL, "eglWaitSyncKHR");
        return fn(dpy, sync, flags);
}

EGLImage eglCreateImage (EGLDisplay dpy, EGLContext ctx, EGLenum target, EGLClientBuffer buffer, const EGLAttrib *attrib_list)
{
        PFNEGLCREATEIMAGEKHRPROC fn = dlsym(NULL, "eglCreateImageKHR");
        return fn(dpy, ctx, target, buffer, attrib_list);
}

EGLBoolean eglDestroyImage (EGLDisplay dpy, EGLImage image)
{
        PFNEGLDESTROYIMAGEKHRPROC fn = dlsym(NULL, "eglDestroyImageKHR");
        return fn(dpy, image);
}

EGLBoolean eglDestroySync (EGLDisplay dpy, EGLSync sync)
{
        PFNEGLDESTROYSYNCKHRPROC fn = dlsym(NULL, "eglDestroySyncKHR");
        return fn(dpy, sync);
}

EGLImage eglCreateSync (EGLDisplay dpy, EGLenum type, const EGLAttrib *attrib_list)
{
        PFNEGLCREATESYNCKHRPROC fn = dlsym(NULL, "eglCreateSyncKHR");
        return fn(dpy, type, attrib_list);
}

EGLSurface eglCreatePlatformPixmapSurface (EGLDisplay dpy, EGLConfig config, void *native_pixmap, const EGLAttrib *attrib_list)
{
        PFNEGLCREATEPLATFORMPIXMAPSURFACEEXTPROC fn =
                dlsym(NULL, "eglCreatePlatformPixmapSurfaceEXT");

        return fn(dpy, config, native_pixmap, attrib_list);
}

EGLSurface eglCreatePlatformWindowSurface (EGLDisplay dpy, EGLConfig config, void *native_pixmap, const EGLAttrib *attrib_list)
{
        PFNEGLCREATEPLATFORMWINDOWSURFACEEXTPROC fn =
                dlsym(NULL, "eglCreatePlatformWindowSurfaceEXT");

        return fn(dpy, config, native_pixmap, attrib_list);
}

EGLDisplay eglGetPlatformDisplay (EGLenum platform, void *native_display, const EGLAttrib *attrib_list)
{
        PFNEGLGETPLATFORMDISPLAYEXTPROC fn =
                dlsym(NULL, "eglGetPlatformDisplayEXT");
        return fn(platform, native_display, attrib_list);
}

EGLBoolean eglGetSyncAttrib (EGLDisplay dpy, EGLSync sync, EGLint attribute, EGLAttrib *value)
{
        PFNEGLGETSYNCATTRIBKHRPROC fn =
                dlsym(NULL, "eglGetSyncAttribKHR");
        return fn(dpy, sync, attribute, value);
}
