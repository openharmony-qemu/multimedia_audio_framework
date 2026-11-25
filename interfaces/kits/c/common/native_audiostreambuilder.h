/*
 * Copyright (c) 2023 Huawei Device Co., Ltd.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

/**
 * @addtogroup OHAudio
 * @{
 *
 * @brief Provide the definition of the C interface for the audio module.
 *
 * @syscap SystemCapability.Multimedia.Audio.Core
 *
 * @since 10
 * @version 1.0
 */

/**
 * @file native_audiostreambuilder.h
 *
 * @brief Declare audio stream builder related interfaces.
 *
 * @syscap SystemCapability.Multimedia.Audio.Core
 * @since 10
 * @version 1.0
 */

#ifndef NATIVE_AUDIOSTREAM_BUILDER_H
#define NATIVE_AUDIOSTREAM_BUILDER_H

#include "native_audiostream_base.h"
#include "native_audiorenderer.h"
#include "native_audiocapturer.h"
#ifdef __cplusplus
extern "C" {
#endif

/**
 * Create a stremBuilder can be used to open a renderer or capturer client.
 *
 * OH_AudioStreamBuilder_Destroy() must be called when you are done using the builder.
 *
 * @since 10
 *
 * @param builder The builder reference to the created result.
 * @param type The stream type to be created. {@link #AUDIOSTREAM_TYPE_RENDERER} or {@link #AUDIOSTREAM_TYPE_CAPTURER}
 * @return {@link #AUDIOSTREAM_SUCCESS} or an undesired error.
 */
OH_AudioStream_Result OH_AudioStreamBuilder_Create(OH_AudioStreamBuilder** builder, OH_AudioStream_Type type);

/**
 * Destroy a streamBulder.
 *
 * This function must be called when you are done using the builder.
 *
 * @since 10
 *
 * @param builder Reference provided by OH_AudioStreamBuilder_Create()
 * @return {@link #AUDIOSTREAM_SUCCESS} or an undesired error.
 */
OH_AudioStream_Result OH_AudioStreamBuilder_Destroy(OH_AudioStreamBuilder* builder);

/*
 * Set the channel count of the capturer client
 *
 * @since 10
 *
 * @param capturer Reference created by OH_AudioStreamBuilder
 * @param channelCount Pointer to a variable that will be set for the channel count.
 * @return {@link #AUDIOSTREAM_SUCCESS} or an undesired error.
 */
OH_AudioStream_Result OH_AudioStreamBuilder_SetSamplingRate(OH_AudioStreamBuilder* builder, int32_t rate);

/*
 * Set the channel count of the stream client
 *
 * @since 10
 *
 * @param builder Reference provided by OH_AudioStreamBuilder_Create()
 * @param channelCount The channel count.
 * @return {@link #AUDIOSTREAM_SUCCESS} or an undesired error.
 */
OH_AudioStream_Result OH_AudioStreamBuilder_SetChannelCount(OH_AudioStreamBuilder* builder, int32_t channelCount);

/*
 * Set the sample format of the stream client
 *
 * @since 10
 *
 * @param builder Reference provided by OH_AudioStreamBuilder_Create()
 * @param format Sample data format.
 * @return {@link #AUDIOSTREAM_SUCCESS} or an undesired error.
 */
OH_AudioStream_Result OH_AudioStreamBuilder_SetSampleFormat(OH_AudioStreamBuilder* builder,
    OH_AudioStream_SampleFormat format);

/*
 * Set the encoding type of the stream client
 *
 * @since 10
 *
 * @param builder Reference provided by OH_AudioStreamBuilder_Create()
 * @param encodingType Encoding type for the stream client, {@link #AUDIOSTREAM_ENCODING_PCM}
 * @return {@link #AUDIOSTREAM_SUCCESS} or an undesired error.
 */
OH_AudioStream_Result OH_AudioStreamBuilder_SetEncodingType(OH_AudioStreamBuilder* builder,
    OH_AudioStream_EncodingType encodingType);

/*
 * Set the latency mode of the stream client
 *
 * @since 10
 *
 * @param builder Reference provided by OH_AudioStreamBuilder_Create()
 * @param latencyMode Latency mode for the stream client.
 * @return {@link #AUDIOSTREAM_SUCCESS} or an undesired error.
 */
OH_AudioStream_Result OH_AudioStreamBuilder_SetLatencyMode(OH_AudioStreamBuilder* builder,
    OH_AudioStream_LatencyMode latencyMode);

/**
 * @brief Set the channel layout to the stream client
 *
 * @since 12
 *
 * @param builder Reference provided by OH_AudioStreamBuilder_Create()
 * @param channelLayout is the layout of the speaker.
 * @return {@link #AUDIOSTREAM_SUCCESS} or an undesired error.
 */
OH_AudioStream_Result OH_AudioStreamBuilder_SetChannelLayout(OH_AudioStreamBuilder* builder,
    OH_AudioChannelLayout channelLayout);

/*
 * Set the renderer information of the stream client
 *
 * @since 10
 *
 * @param builder Reference provided by OH_AudioStreamBuilder_Create()
 * @param usage Set the stream usage for the renderer client.
 * @return {@link #AUDIOSTREAM_SUCCESS} or an undesired error.
 */
OH_AudioStream_Result OH_AudioStreamBuilder_SetRendererInfo(OH_AudioStreamBuilder* builder,
    OH_AudioStream_Usage usage);

/*
 * Set the renderer mode of the stream client
 *
 * @param builder Reference provided by OH_AudioStreamBuilder_Create()
 * @param volumeMode Set the stream volume mode for the renderer client.
 * @return {@link #AUDIOSTREAM_SUCCESS} or an undesired error.
 */
OH_AudioStream_Result OH_AudioStreamBuilder_SetVolumeMode(OH_AudioStreamBuilder* builder,
    OH_AudioStream_VolumeMode volumeMode);

/*
 * Set the capturer information of the stream client
 *
 * @since 10
 *
 * @param builder Reference provided by OH_AudioStreamBuilder_Create()
 * @param sourceType Set the source type for the capturer client.
 * @return {@link #AUDIOSTREAM_SUCCESS} or an undesired error.
 */
OH_AudioStream_Result OH_AudioStreamBuilder_SetCapturerInfo(OH_AudioStreamBuilder* builder,
    OH_AudioStream_SourceType sourceType);

/*
 * Set the callbacks for the renderer client
 *
 * @deprecated since 18
 * @useinstead Set the callback functions separately using OH_AudioStreamBuilder_SetRendererWriteDataCallback,
 * OH_AudioStreamBuilder_SetRendererInterruptCallback, OH_AudioStreamBuilder_SetRendererOutputDeviceChangeCallback
 * and OH_AudioStreamBuilder_SetRendererErrorCallback.
 * @since 10
 *
 * @param builder Reference provided by OH_AudioStreamBuilder_Create()
 * @param callbacks Callbacks to the functions that will process renderer stream.
 * @param userData Pointer to an application data structure that will be passed to the callback functions.
 * @return {@link #AUDIOSTREAM_SUCCESS} or an undesired error.
 */
OH_AudioStream_Result OH_AudioStreamBuilder_SetRendererCallback(OH_AudioStreamBuilder* builder,
    OH_AudioRenderer_Callbacks callbacks, void* userData);

/**
 * @brief Set the callback when the output device of an audio renderer changed.
 *
 * @param builder Reference provided by OH_AudioStreamBuilder_Create()
 * @param callback Callback to the function that will process this device change event.
 * @param userData Pointer to an application data structure that will be passed to the callback functions.
 * @return {@link #AUDIOSTREAM_SUCCESS} or an undesired error.
 * @since 11
 */
OH_AudioStream_Result OH_AudioStreamBuilder_SetRendererOutputDeviceChangeCallback(OH_AudioStreamBuilder* builder,
    OH_AudioRenderer_OutputDeviceChangeCallback callback, void* userData);


/*
 * Set the callbacks for the capturer client
 *
 * @deprecated since 18
 * @useinstead Set the callback functions separately using OH_AudioStreamBuilder_SetCapturerReadDataCallback,
 * OH_AudioStreamBuilder_SetCapturerDeviceChangeCallback, OH_AudioStreamBuilder_SetCapturerInterruptCallback
 * and OH_AudioStreamBuilder_SetCapturerErrorCallback.
 * @since 10
 *
 * @param builder Reference provided by OH_AudioStreamBuilder_Create()
 * @param callbacks Callbacks to the functions that will process capturer stream.
 * @param userData Pointer to an application data structure that will be passed to the callback functions.
 * @return {@link #AUDIOSTREAM_SUCCESS} or an undesired error.
 */
OH_AudioStream_Result OH_AudioStreamBuilder_SetCapturerCallback(OH_AudioStreamBuilder* builder,
    OH_AudioCapturer_Callbacks callbacks, void* userData);

/*
 * Create the audio renderer client.
 *
 * @since 10
 *
 * @param builder Reference provided by OH_AudioStreamBuilder_Create()
 * @param audioRenderer Pointer to a viriable to receive the stream client.
 * @return {@link #AUDIOSTREAM_SUCCESS} or an undesired error.
 */
OH_AudioStream_Result OH_AudioStreamBuilder_GenerateRenderer(OH_AudioStreamBuilder* builder,
    OH_AudioRenderer** audioRenderer);
/*
 * Create the audio capturer client.
 *
 * @since 10
 *
 * @param builder Reference provided by OH_AudioStreamBuilder_Create()
 * @param audioCapturer Pointer to a viriable to receive the stream client.
 * @return {@link #AUDIOSTREAM_SUCCESS} or an undesired error.
 */
OH_AudioStream_Result OH_AudioStreamBuilder_GenerateCapturer(OH_AudioStreamBuilder* builder,
    OH_AudioCapturer** audioCapturer);

OH_AudioStream_Result OH_AudioStreamBuilder_SetFrameSizeInCallback(OH_AudioStreamBuilder* builder,
    int32_t frameSize);

/*
 * Set stream privacy type for plabck capture.
 *
 * @since 12
 *
 * @param builder Reference provided by OH_AudioStreamBuilder_Create().
 * @param privacy The privacy type to be set.{@link #AUDIO_STREAM_PRIVACY_TYPE_PUBLIC} or
 *     {@link #AUDIO_STREAM_PRIVACY_TYPE_PRIVATE}.
 * @return {@link #AUDIOSTREAM_SUCCESS} or an undesired error.
 */
OH_AudioStream_Result OH_AudioStreamBuilder_SetRendererPrivacy(OH_AudioStreamBuilder* builder,
    OH_AudioStream_PrivacyType privacy);

/*
 * Set the interrupt mode of the stream client
 *
 * @since 12
 *
 * @param builder Reference provided by OH_AudioStreamBuilder_Create()
 * @param mode The audio interrupt mode
 * @return {@link #AUDIOSTREAM_SUCCESS} or an undesired error.
 */
OH_AudioStream_Result OH_AudioStreamBuilder_SetRendererInterruptMode(OH_AudioStreamBuilder* builder,
    OH_AudioInterrupt_Mode mode);

/**
 * @brief Set the callback of writing metadata to the renderer client
 *
 * @since 12
 *
 * @param builder Reference provided by OH_AudioStreamBuilder_Create()
 * @param callback Callback to the functions that will write audio data with metadata to the renderer.
 * @param userData Pointer to an application data structure that will be passed to the callback functions.
 * @return {@link #AUDIOSTREAM_SUCCESS} or an undesired error.
 */
OH_AudioStream_Result OH_AudioStreamBuilder_SetWriteDataWithMetadataCallback(OH_AudioStreamBuilder* builder,
    OH_AudioRenderer_WriteDataWithMetadataCallback callback, void* userData);

/**
 * @brief Set the callback of writing data to renderer client.
 *
 * This function is similar with {@link OH_AudioStreamBuilder_SetRendererCallback}. Only the last callback set by
 * OH_AudioStreamBuilder_SetRendererCallback or this function will become effective.
 *
 * @param builder Builder provided by OH_AudioStreamBuilder_Create()
 * @param callback Callback to functions that will write audio data to renderer client.
 * @param userData Pointer to an application data structure that will be passed to the callback functions.
 * @return Result code.
 *     {@link AUDIOSTREAM_SUCCESS} Success.
 *     {@link AUDIOSTREAM_ERROR_INVALID_PARAM} Parameter is invalid, e.g. builder is nullptr, e.t.c.
 * @since 12
 */
OH_AudioStream_Result OH_AudioStreamBuilder_SetRendererWriteDataCallback(OH_AudioStreamBuilder* builder,
    OH_AudioRenderer_OnWriteDataCallback callback, void* userData);

/**
 * @brief Set the callback of writing data to renderer client.
 *
 * This function is similar with {@link OH_AudioStreamBuilder_SetRendererWriteDataCallback}. Only the last callback set
 * by OH_AudioStreamBuilder_SetRendererWriteDataCallback or this function will become effective. Different with
 * OH_AudioStreamBuilder_SetRendererWriteDataCallback, the callback in this function can return audio data of any
 * length.
 *
 * @param builder Builder provided by OH_AudioStreamBuilder_Create()
 * @param callback Callback to functions that will write audio data to renderer client.
 * @param userData Pointer to an application data structure that will be passed to the callback functions.
 * @return Result code.
 *     {@link AUDIOSTREAM_SUCCESS} Success.
 *     {@link AUDIOSTREAM_ERROR_INVALID_PARAM} Parameter is invalid, e.g. builder is nullptr, e.t.c.
 * @since 20
 */
OH_AudioStream_Result OH_AudioStreamBuilder_SetRendererWriteDataCallbackAdvanced(OH_AudioStreamBuilder* builder,
    OH_AudioRenderer_OnWriteDataCallbackAdvanced callback, void* userData);

/**
 * @brief Set the callback of interrupt event to renderer client.
 *
 * This function is similar with {@link OH_AudioStreamBuilder_SetRendererCallback}. Only the last callback set by
 * OH_AudioStreamBuilder_SetRendererCallback or this function will become effective.
 *
 * @param builder Builder provided by OH_AudioStreamBuilder_Create()
 * @param callback Callback to functions that will inte to renderer client.
 * @param userData Pointer to an application data structure that will be passed to the callback functions.
 * @return Result code.
 *     {@link AUDIOSTREAM_SUCCESS} Success.
 *     {@link AUDIOSTREAM_ERROR_INVALID_PARAM} Parameter is invalid, e.g. builder is nullptr, e.t.c.
 * @since 18
 */
OH_AudioStream_Result OH_AudioStreamBuilder_SetRendererInterruptCallback(OH_AudioStreamBuilder* builder,
    OH_AudioRenderer_OnInterruptCallback callback, void* userData);

/**
 * @brief Set the callback of error code to renderer client.
 *
 * This function is similar with {@link OH_AudioStreamBuilder_SetRendererCallback}. Only the last callback set by
 * OH_AudioStreamBuilder_SetRendererCallback or this function will become effective.
 *
 * @param builder Builder provided by OH_AudioStreamBuilder_Create()
 * @param callback Callback to functions that will inte to renderer client.
 * @param userData Pointer to an application data structure that will be passed to the callback functions.
 * @return Result code.
 *     {@link AUDIOSTREAM_SUCCESS} Success.
 *     {@link AUDIOSTREAM_ERROR_INVALID_PARAM} Parameter is invalid, e.g. builder is nullptr, e.t.c.
 * @since 18
 */
OH_AudioStream_Result OH_AudioStreamBuilder_SetRendererErrorCallback(OH_AudioStreamBuilder* builder,
    OH_AudioRenderer_OnErrorCallback callback, void* userData);

/**
 * @brief Set the callback of reading data to capturer client.
 *
 * This function is similar with {@link OH_AudioStreamBuilder_SetCapturerCallback}. Only the last callback set by
 * OH_AudioStreamBuilder_SetCapturerCallback or this function will become effective.
 *
 * @param builder Builder provided by OH_AudioStreamBuilder_Create()
 * @param callback Callback to functions that will read audio data to capturer client.
 * @param userData Pointer to an application data structure that will eb passed to the callback functions.
 * @return Result code.
 *     {@link AUDIOSTREAM_SUCCESS} Success.
 *     {@link AUDIOSTREAM_ERROR_INVALID_PARAM} Parameter is invalid, e.g. builder is nullptr, e.t.c.
 * @since 18
 */
OH_AudioStream_Result OH_AudioStreamBuilder_SetCapturerReadDataCallback(OH_AudioStreamBuilder* builder,
    OH_AudioCapturer_OnReadDataCallback callback, void* userData);

/**
 * @brief Set the callback of stream event to capturer client.
 *
 * This function is similar with {@link OH_AudioStreamBuilder_SetCapturerCallback}. Only the last callback set by
 * OH_AudioStreamBuilder_SetCapturerCallback or this function will become effective.
 *
 * @param builder Builder provided by OH_AudioStreamBuilder_Create()
 * @param callback Callback to functions that will handle audio capturer stream events to capturer client.
 * @param userData Pointer to an application data structure that will eb passed to the callback functions.
 * @return Result code.
 *     {@link AUDIOSTREAM_SUCCESS} Success.
 *     {@link AUDIOSTREAM_ERROR_INVALID_PARAM} Parameter is invalid, e.g. builder is nullptr, e.t.c.
 * @since 18
 */
OH_AudioStream_Result OH_AudioStreamBuilder_SetCapturerDeviceChangeCallback(OH_AudioStreamBuilder* builder,
    OH_AudioCapturer_OnDeviceChangeCallback callback, void* userData);

/**
 * @brief Callback function of  interrupt event.
 *
 * This function is similar with {@OH_AudioStreamBuilder_SetCapturerCallback}. Only the last callback set by
 * OH_AudioStreamBuilder_SetCapturerCallback or this function will become effective.
 *
 * @param builder builder provided by OH_AudioStreamBuilder_Create().
 * @param callback Callback to Function that will int to capturer client.
 * @param userData User data which is passed by user.
 * @return result code.
 * @since 18
 */
OH_AudioStream_Result OH_AudioStreamBuilder_SetCapturerInterruptCallback(OH_AudioStreamBuilder* builder,
    OH_AudioCapturer_OnInterruptCallback callback, void* userData);

/**
 * @brief Callback function of  error event.
 *
 * This function is similar with {@OH_AudioStreamBuilder_SetCapturerCallback}. Only the last callback set by
 * OH_AudioStreamBuilder_SetCapturerCallback or this function will become effective.
 *
 * @param builder builder provided by OH_AudioStreamBuilder_Create().
 * @param callback Callback to Function that will int to capturer client.
 * @param userData User data which is passed by user.
 * @return result code.
 * @since 18
 */
OH_AudioStream_Result OH_AudioStreamBuilder_SetCapturerErrorCallback(OH_AudioStreamBuilder* builder,
    OH_AudioCapturer_OnErrorCallback callback, void* userData);

/**
 * @brief Set audio capturer configuration, if app want its recorder only to be muted instead of interrupted.
 *
 * @param builder reference provided by OH_AudioStreamBuilder_Create()
 * @param muteWhenInterrupted use {@code true} if application want to be muted instead of interrupted.
 * @return function result code:
 *     {@link AUDIOSTREAM_SUCCESS} if the execution is successful.
 *     {@link AUDIOSTREAM_ERROR_INVALID_PARAM} the param of builder is nullptr.
 * @since 20
 */
OH_AudioStream_Result OH_AudioStreamBuilder_SetCapturerWillMuteWhenInterrupted(OH_AudioStreamBuilder* builder,
    bool muteWhenInterrupted);

/**
 * @brief Set the callback of fast status change event for audio renderer.
 *
 * @param builder Builder provided by OH_AudioStreamBuilder_Create()
 * @param callback Callback function that will recevie the fast status change event.
 * @param userData Pointer to an application data structure that will be passed to the callback functions.
 * @return
 *     {@link AUDIOSTREAM_SUCCESS} if the execution is successful.
 *     {@link AUDIOSTREAM_ERROR_INVALID_PARAM} the param of builder or callback is nullptr.
 * @since 20
 */
OH_AudioStream_Result OH_AudioStreamBuilder_SetRendererFastStatusChangeCallback(OH_AudioStreamBuilder* builder,
    OH_AudioRenderer_OnFastStatusChange callback, void* userData);

/**
 * @brief Set the callback of fast status change event for audio capturer.
 *
 * @param builder Builder provided by OH_AudioStreamBuilder_Create()
 * @param callback Callback function that will recevie the fast status change event.
 * @param userData Pointer to an application data structure that will be passed to the callback functions.
 * @return
 *     {@link AUDIOSTREAM_SUCCESS} if the execution is successful.
 *     {@link AUDIOSTREAM_ERROR_INVALID_PARAM} the param of builder or callback is nullptr.
 * @since 20
 */
OH_AudioStream_Result OH_AudioStreamBuilder_SetCapturerFastStatusChangeCallback(OH_AudioStreamBuilder* builder,
    OH_AudioCapturer_OnFastStatusChange callback, void* userData);

/**
 * @brief Sets if the audio capturer can capture the audio data affected by loopback effect.
 * When the same process enables reverb effect for audio loopback in hardware mode, and the
 * target audio capturer is in {@link AUDIOSTREAM_LATENCY_MODE_FAST} mode, this function
 * will take effect.
 *
 * @param builder reference provided by OH_AudioStreamBuilder_Create().
 * @param enabled Whether application want to get audio data affected by loopback effect.
 * @return function result code:
 *     {@link AUDIOSTREAM_SUCCESS} if the execution is successful.
 *     {@link AUDIOSTREAM_ERROR_INVALID_PARAM} the param of builder is nullptr.
 * @since 26.0.0
 */
OH_AudioStream_Result OH_AudioStreamBuilder_SetCapturerLoopbackEffectEnabled(
    OH_AudioStreamBuilder* builder, bool enabled);

/**
 * @brief Sets keep running flag for AudioRenderer stream.
 * By default, audio driver will enter standby mode when there is no audio data for a while, but some applications
 * want to disable auto standby to achieve lower audio starting latency.
 * This function only supports system application to use while using {@link #AUDIOSTREAM_LATENCY_MODE_FAST}
 * latency mode. If not supported, audio system will keep enabling auto standby.
 * @param builder Builder provided by OH_AudioStreamBuilder_Create().
 * @param keepRunning use {@code true} to enable keep running function. Default value is {@code false}.
 * @return
 *     {@link #AUDIOSTREAM_SUCCESS} if the execution is successful.
 *     {@link #AUDIOSTREAM_ERROR_INVALID_PARAM} the param of builder is nullptr.
 * @since 23
*/
OH_AudioStream_Result OH_AudioStreamBuilder_SetRendererKeepRunning(OH_AudioStreamBuilder* builder, bool keepRunning);

/**
 * Sets target mode when using playback capture. Mode will decide what kind of streams to capture.
 * This function is only available for {@link #AUDIOSTREAM_TYPE_CAPTURER} type.
 * After setting playback capture mode, the {@link #OH_AudioStream_SourceType} will be ignored, so
 * caller do not need to use {@link #OH_AudioStreamBuilder_SetCapturerInfo} if you only want to capture
 * playback streams.
 * Note that playback capture is only available for specific system applications currently, others do
 * not have authorization.
 *
 * @param builder Reference provided by OH_AudioStreamBuilder_Create().
 * @param mode The playback capture mode to set. This can be a combination of the available
 *     {@link #OH_AudioStream_PlaybackCaptureMode}.
 * @return Function result code:
 *     {@link #AUDIOSTREAM_SUCCESS} If the execution is successful.
 *     {@link #AUDIOSTREAM_ERROR_INVALID_PARAM} 1.The param of builder is nullptr;
 *                                             2.The param of mode is invalid.
 * @since 23
 */
OH_AudioStream_Result OH_AudioStreamBuilder_SetPlaybackCaptureMode(OH_AudioStreamBuilder* builder,
    uint32_t mode);

/**
 * @brief Sets the callback to receive when the sensitive warning message playback is finished for
 * voice downlink capturer stream.
 * This function is only needed when using {@link AUDIOSTREAM_SOURCE_TYPE_VOICE_DOWNLINK} to record.
 * This callback must be successfully set, otherwise the capturer can not be created.
 * The sensitive warning message will be automatically added to the voice data sent to the other
 * end of the call right after the audio capturer is created.
 * The application should wait for the callback result before starting the capturer, otherwise an
 * error will be returned by {@link OH_AudioCapturer_Start}.
 * Make sure the audio capturer is created after the voice call started, otherwise the message will
 * be played in local.
 *
 * @param builder The pointer to the {@link OH_AudioStreamBuilder} object created
 *     by {@link OH_AudioStreamBuilder_Create}.
 * @param callback Callback to the functions that will process capturer stream, NULL value is not allowed.
 * @param userData The pointer to user data, which will be passed back to the application in the callback.
 *     If application does not need to pass any data, NULL value is also allowed. But if data is not NULL, the
 *        caller should check whether the data is still valid when receive the callback.
 * @return <ul>
 *         <li>{@link AUDIOSTREAM_SUCCESS} If the execution is successful.</li>
 *         <li>{@link AUDIOSTREAM_ERROR_INVALID_PARAM} The param of builder or callback is nullptr.</li>
 *         </ul>
 * @since 26.0.0
 */
OH_AudioStream_Result OH_AudioStreamBuilder_SetSensitiveRecordPermitCallback(
    OH_AudioStreamBuilder* builder, OH_AudioCapturer_SensitiveRecordPermitCallback callback, void* userData);

/**
 * @brief Sets phone number and token for voice downlink capturer stream.
 * This function is only needed when using {@link AUDIOSTREAM_SOURCE_TYPE_VOICE_DOWNLINK} to record.
 * The phone number and token must be successfully set, otherwise the capturer can not be created. They
 * will be used to check whether the voice downlink capturer matches the cellular call.
 *
 * @param builder The pointer to the {@link OH_AudioStreamBuilder} object created
 *     by {@link OH_AudioStreamBuilder_Create}.
 * @param cellularRecordPhoneNum The phone number for the target cellular call, which is used in makeCallWithToken(),
 *     NULL value is not allowed.
 * @param cellularRecordToken The token for the target cellular call, which can be obtained by makeCallWithToken()
 *     function from call management, NULL value is not allowed.
 * @return <ul>
 *         <li>{@link AUDIOSTREAM_SUCCESS} If the execution is successful.</li>
 *         <li>{@link AUDIOSTREAM_ERROR_INVALID_PARAM} The param of builder,
 *              cellularRecordPhoneNum or cellularRecordToken is nullptr.</li>
 *         </ul>
 * @since 26.0.0
 */
OH_AudioStream_Result OH_AudioStreamBuilder_SetCellularRecordSecurityParams(
    OH_AudioStreamBuilder* builder, const char* cellularRecordPhoneNum, const char* cellularRecordToken);

/**
 * @brief Sets whether offload is allowed for the audio renderer stream.
 * When offload is allowed, the audio system may choose to use an offload path
 * if the device and stream configuration support it.
 * This function is only available for {@link #AUDIOSTREAM_TYPE_RENDERER} type.
 *
 * @param builder Builder provided by OH_AudioStreamBuilder_Create().
 * @param allowed Use {@code true} to allow offload. Default value is {@code true}.
 * @return
 *     {@link #AUDIOSTREAM_SUCCESS} if the execution is successful.
 *     {@link #AUDIOSTREAM_ERROR_INVALID_PARAM} 1.The param of builder is nullptr;
 *                                             2.The builder is not for renderer.
 * @since 26.1.0
 */
OH_AudioStream_Result OH_AudioStreamBuilder_SetOffloadAllowed(OH_AudioStreamBuilder* builder, bool allowed);

/**
 * @brief Sets whether to keep the audio path active when the renderer stream plays silent data.
 * Silent data includes zero volume and all-zero input data. The default value is **false**.
 * When it is set to **true**, the audio path and hardware are not powered off while the stream
 * plays silent data, so no startup delay is introduced when audible data resumes.
 * When it is set to **false**, the default power-off policy is applied to save power.
 * This function must be called before {@link OH_AudioStreamBuilder_GenerateRenderer}, otherwise
 * the setting does not affect the generated stream.
 *
 * @param builder The pointer to the {@link OH_AudioStreamBuilder} object created
 *     by {@link OH_AudioStreamBuilder_Create}.
 * @param keepActive Indicates whether to keep the audio path active when silent data is played.
 *     **true** means keeping the audio path active, **false** means applying the default
 *     power-off policy.
 * @return <ul>
 *         <li>{@link AUDIOSTREAM_SUCCESS} If the execution is successful.</li>
 *         <li>{@link AUDIOSTREAM_ERROR_INVALID_PARAM} The param of builder is nullptr, or the
 *             builder is not a renderer builder.</li>
 *         </ul>
 * @since 26.1.0
 */
OH_AudioStream_Result OH_AudioStreamBuilder_SetKeepActiveOnSilence(OH_AudioStreamBuilder* builder, bool keepActive);

#ifdef __cplusplus
}
#endif

#endif // NATIVE_AUDIOSTREAM_BUILDER_H
