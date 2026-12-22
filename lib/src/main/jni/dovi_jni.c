#include <jni.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include <libdovi/rpu_parser.h>

#define DOVI_MODE_PROFILE_8_1 2
#define DOVI_EL_TYPE_NONE 0
#define DOVI_EL_TYPE_MEL 1
#define DOVI_EL_TYPE_FEL 2

static jint classify_el_type(const char *el_type) {
    if (el_type == NULL) {
        return DOVI_EL_TYPE_NONE;
    }
    if (strcmp(el_type, "FEL") == 0) {
        return DOVI_EL_TYPE_FEL;
    }
    if (strcmp(el_type, "MEL") == 0) {
        return DOVI_EL_TYPE_MEL;
    }
    return DOVI_EL_TYPE_NONE;
}

JNIEXPORT jint JNICALL
Java_is_xyz_mpv_DoviLib_nativeVersion(JNIEnv *env, jclass clazz) {
    (void) env;
    (void) clazz;
    return 1;
}

JNIEXPORT jintArray JNICALL
Java_is_xyz_mpv_DoviLib_nativeParseRpuInfo(
    JNIEnv *env,
    jclass clazz,
    jbyteArray nalu_array,
    jint offset,
    jint length
) {
    (void) clazz;
    if (nalu_array == NULL || offset < 0 || length <= 2) {
        return NULL;
    }
    jsize array_len = (*env)->GetArrayLength(env, nalu_array);
    if (offset > array_len || length > array_len - offset) {
        return NULL;
    }

    jbyte *bytes = (*env)->GetByteArrayElements(env, nalu_array, NULL);
    if (bytes == NULL) {
        return NULL;
    }

    DoviRpuOpaque *rpu = dovi_parse_unspec62_nalu((const uint8_t *) (bytes + offset), (size_t) length);
    (*env)->ReleaseByteArrayElements(env, nalu_array, bytes, JNI_ABORT);

    if (rpu == NULL) {
        return NULL;
    }

    jintArray result = NULL;
    if (dovi_rpu_get_error(rpu) == NULL) {
        const DoviRpuDataHeader *hdr = dovi_rpu_get_header(rpu);
        if (hdr != NULL) {
            jint info[2];
            info[0] = (jint) hdr->guessed_profile;
            info[1] = classify_el_type(hdr->el_type);
            dovi_rpu_free_header(hdr);

            result = (*env)->NewIntArray(env, 2);
            if (result != NULL) {
                (*env)->SetIntArrayRegion(env, result, 0, 2, info);
            }
        }
    }

    dovi_rpu_free(rpu);
    return result;
}

JNIEXPORT jbyteArray JNICALL
Java_is_xyz_mpv_DoviLib_nativeConvertRpuToProfile81(
    JNIEnv *env,
    jclass clazz,
    jbyteArray nalu_array,
    jint offset,
    jint length
) {
    (void) clazz;
    if (nalu_array == NULL || offset < 0 || length <= 2) {
        return NULL;
    }
    jsize array_len = (*env)->GetArrayLength(env, nalu_array);
    if (offset > array_len || length > array_len - offset) {
        return NULL;
    }

    jbyte *bytes = (*env)->GetByteArrayElements(env, nalu_array, NULL);
    if (bytes == NULL) {
        return NULL;
    }

    DoviRpuOpaque *rpu = dovi_parse_unspec62_nalu((const uint8_t *) (bytes + offset), (size_t) length);
    (*env)->ReleaseByteArrayElements(env, nalu_array, bytes, JNI_ABORT);

    if (rpu == NULL) {
        return NULL;
    }

    jbyteArray result = NULL;
    if (dovi_rpu_get_error(rpu) == NULL) {
        const DoviRpuDataHeader *hdr = dovi_rpu_get_header(rpu);
        uint8_t profile = 0;
        if (hdr != NULL) {
            profile = hdr->guessed_profile;
            dovi_rpu_free_header(hdr);
        }

        if (profile == 7 && dovi_convert_rpu_with_mode(rpu, DOVI_MODE_PROFILE_8_1) == 0) {
            const DoviData *out = dovi_write_unspec62_nalu(rpu);
            if (out != NULL) {
                if (out->data != NULL && out->len > 2 && out->len <= (size_t) 0x7fffffff) {
                    result = (*env)->NewByteArray(env, (jsize) out->len);
                    if (result != NULL) {
                        (*env)->SetByteArrayRegion(env, result, 0, (jsize) out->len, (const jbyte *) out->data);
                    }
                }
                dovi_data_free(out);
            }
        }
    }

    dovi_rpu_free(rpu);
    return result;
}
