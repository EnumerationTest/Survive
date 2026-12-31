// Blood's Android host, with our own entry point in front of it:
//  * enter the app's private data directory, so relative save paths are durable;
//  * register the Java VM, which the renderer needs before it can draw any text.
#ifdef __ANDROID__
#include <android/log.h>
#include <android/native_activity.h>
#include <unistd.h>
#include "ui/android/host/vulkan_android.h"

#define ANativeActivity_onCreate blood_host_on_create
#include "ui/android/host/native_activity.c"
#undef ANativeActivity_onCreate

__attribute__((visibility("default")))
void ANativeActivity_onCreate(ANativeActivity *activity, void *state, size_t size) {
    if (activity == NULL) return;
    if (activity->internalDataPath && chdir(activity->internalDataPath) != 0) {
        __android_log_print(ANDROID_LOG_ERROR, "Survivor", "cannot enter data directory");
    }
    blood_android_vulkan_set_jvm(activity->vm);
    blood_host_on_create(activity, state, size);
}
#else
typedef int survivor_native_activity_unused;
#endif
