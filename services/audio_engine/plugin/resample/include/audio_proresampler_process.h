/*
 * Copyright (c) 2025 Huawei Device Co., Ltd.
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
#ifndef AUDIO_PRORESAMPLER_PROCESS_H
#define AUDIO_PRORESAMPLER_PROCESS_H
#if !defined(DISABLE_SIMD) && \
    (defined(__aarch64__) || (defined(__arm__) && defined(__ARM_NEON__)))
// enable arm Simd
#include <arm_neon.h>
#define USE_ARM_NEON 1
#else
// disable SIMD.
#define USE_ARM_NEON 0
#endif

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

    typedef enum MultiplyFilterFunMethod {
        MULTIPLY_FILTER_FUN_SYMMETRIC_ODD_UP,
        MULTIPLY_FILTER_FUN_SYMMETRIC_EVEN_UP,
        MULTIPLY_FILTER_FUN_UP,
        MULTIPLY_FILTER_FUN_SYMMETRIC_ODD_DOWN,
        MULTIPLY_FILTER_FUN_SYMMETRIC_EVEN_DOWN,
        MULTIPLY_FILTER_FUN_DOWN,
        MULTIPLY_FILTER_FUN_MAX
    } MultiplyFilterFunT;

    enum {
        RESAMPLER_ERR_SUCCESS = 0,
        RESAMPLER_ERR_ALLOC_FAILED = -1,
        RESAMPLER_ERR_INVALID_ARG = -2,
        RESAMPLER_ERR_OVERFLOW = -3
    };
    
    #define MAX_RATIO_INTEGRAL_METHOD 32
    #define MAX_LIMIT_POLYNUM         327680
    #define MAX_DWNSMPLE_FILT_LEN     256

    typedef struct SingleStagePolyphaseResamplerState SingleStagePolyphaseResamplerState;

    typedef int32_t (*ResamplerMethod)(SingleStagePolyphaseResamplerState* state, const float* in,
        uint32_t* inputLength, float* out, uint32_t* outputLength);
    typedef void (*MultiplyFilterFun)(SingleStagePolyphaseResamplerState* state,
        const float* coeffs, const float* inputs, float* outputs, int32_t subfilterNum);


    /**
     * @brief Resampler state
     *
     */
    struct SingleStagePolyphaseResamplerState {
        uint32_t decimateFactor; /** Integer decimation factor */
        uint32_t interpolateFactor; /** Integer interpolation factor */

        int32_t quality; /** Parameter for resampler quality (0~10) */
        uint32_t numChannels; /** Number of channels */
        uint32_t filterLength; /** Number of taps of anti-aliasing/imaging filter */
        uint32_t bufferSize; /** Number of buffer samples for each channel */
        uint32_t quoSamplerateRatio; /** Quotient of (input sampling frequency)/(output sampling frequency) */
        uint32_t remSamplerateRatio; /** remainder of (input sampling frequency)/(output sampling frequency) */
        uint32_t polyphaseFactor; /** Number of polyphase factor */
        int32_t gainCorrection; /** gain correction for filter coefficinents */
        float cutoff; /** Normalized cutoff frequency of anti-aliasing/imaging filter */
        float coshParameter; /** Parameter of cosh window for adjusting side-lobe decay of filter */
        int32_t isInitialized; /** If the state is initialized, isInitialized=1. */
        int32_t isStarted; /** Once the resampler has processed, isStarted = 1. */

        uint32_t inputIndex; /** Index of the input to be processed. */
        uint32_t subfilterNum; /** What number of polyphase subfilters to use. */
        uint32_t magicSamples; /** Used for variable sampling frequency (don't need this?) */

        float* inputMemory; /** An array that stores the inputs to be processed. */
        uint32_t inputMemorySize; /** Size of inputMemory. (bufferSize + filterLength + 1) */
        float* filterCoefficients; /** An array that stores the polyphase filters. */
        uint32_t filterCoefficientsSize; /** Size of filterCoefficients. */
        ResamplerMethod resamplerFunction; /** A pointer to the function used for resampling. */
        MultiplyFilterFun multiplyFunSeq[MAX_RATIO_INTEGRAL_METHOD];
    };

/**
 * @brief Create a new resampler state.
 *
 * @param numChannels Number of channels.
 * @param decimateFactor Integer decimation factor (input sampling frequency).
 * @param interpolateFactor Integer interpolation factor (output sampling frequency).
 * @param quality Parameter for determining resampling quality level between 0 (poor) and 10 (best).
 * @param err
 * @return SingleStagePolyphaseResamplerState* Created resampler state used for process
 */
    SingleStagePolyphaseResamplerState* SingleStagePolyphaseResamplerInit(uint32_t numChannels,
        uint32_t decimateFactor, uint32_t interpolateFactor, int32_t quality, int32_t* err);


    /**
     * @brief Set (update) the input/output sampling rates.
     *
     * @param state Resampler state
     * @param decimateFactor Integer decimation factor (input sampling frequency).
     * @param interpolateFactor Integer interpolation factor (output sampling frequency).
     * @return int32_t returns 0 if the function terminates normally.
     */
    int32_t SingleStagePolyphaseResamplerSetRate(SingleStagePolyphaseResamplerState* state,
        uint32_t decimateFactor, uint32_t interpolateFactor);

    /**
     * @brief
     *
     * @param state Resampler state.
     * @return int32_t returns 0 if the function terminates normally.
     */
    int32_t SingleStagePolyphaseResamplerSkipHalfTaps(SingleStagePolyphaseResamplerState* state);


    /**
     * @brief Reset the buffers of the resampler.
     *
     * @param state Resampler state.
     * @return int32_t returns 0 if the function terminates normally.
     */
    int32_t SingleStagePolyphaseResamplerResetMem(SingleStagePolyphaseResamplerState* state);

    /**
     * @brief Release the memory for the resampler state
     *
     * @param state Resampler state.
     */
    void SingleStagePolyphaseResamplerFree(SingleStagePolyphaseResamplerState* state);


    /**
     * @brief Resample an input array.
     *
     * @param state resampler state
     * @param in Input array.
     * @param inputLength Number of input samples.
     * @param out Output array.
     * @param outputLength Number of input samples.
     * @return int32_t returns 0 if the function terminates normally.
     */
    int32_t SingleStagePolyphaseResamplerProcess(SingleStagePolyphaseResamplerState* state,
        const float* in, uint32_t* inputLength, float* out, uint32_t* outputLength);

    /* PCM sample formats for the direct-call conversion helpers below.
       Enum values equal the bit width; AUDIO_PCM_F32_LE is 32-bit float. */
    typedef enum AudioPcmFormat {
        AUDIO_PCM_S16_LE = 16,
        AUDIO_PCM_S24_LE = 24,
        AUDIO_PCM_S32_LE = 32,
        AUDIO_PCM_F32_LE = 33
    } AudioPcmFormat;

    enum {
        AUDIO_PCM_ALGO_SUCCESS = 0,
        AUDIO_PCM_ALGO_ERR_INVALID_PARAM = -1,
        AUDIO_PCM_ALGO_ERR_NO_MEMORY = -2,
        AUDIO_PCM_ALGO_ERR_OPERATION_FAILED = -3
    };

    /**
     * @brief Convert interleaved PCM samples to float samples in [-1.0, 1.0].
     * @param format PCM sample format.
     * @param pcmData Input PCM data.
     * @param sampleCount Total sample count (frames * channels).
     * @param outData Output float buffer, caller allocated.
     * @return int32_t AUDIO_PCM_ALGO_SUCCESS on success, negative error code otherwise.
     */
    int32_t ConvertPcmToFloat(AudioPcmFormat format, const void* pcmData, int32_t sampleCount, float* outData);

    /**
     * @brief Convert float samples in [-1.0, 1.0] to interleaved PCM samples.
     * @param format PCM sample format.
     * @param inData Input float buffer.
     * @param sampleCount Total sample count (frames * channels).
     * @param outPcm Output PCM buffer, caller allocated.
     * @return int32_t AUDIO_PCM_ALGO_SUCCESS on success, negative error code otherwise.
     */
    int32_t ConvertFloatToPcm(AudioPcmFormat format, const float* inData, int32_t sampleCount, void* outPcm);

    /**
     * @brief Memory length in bytes for sampleCount frames: sampleCount * channels * bytesPerSample.
     * @param format PCM sample format.
     * @param channels Channel count.
     * @param sampleCount Frames per channel.
     * @return int32_t Byte length, or a negative error code on invalid parameters / int32 overflow.
     */
    int32_t AudioFormatCalcMemLength(AudioPcmFormat format, int32_t channels, int32_t sampleCount);

    /* ---- unified PCM resampler (joint conversion) ----
       Converts between full PCM geometries -- sample rate + channel count +
       sample format -- in one call, PCM in / PCM out. This is the joint-
       conversion shape direct callers had with PulseAudio's pa_resampler.
       The resampling stage is streaming: each call consumes the given input
       block and produces the frames the ratio actually yields (220/221
       alternating for 48k -> 44.1k at 5 ms ticks), with the fractional
       remainder carried inside the handle -- no zero padding, no dropped
       samples, total duration conserved. The engine runs on
       min(inChannel, outChannel) channels (per-channel linear filtering makes
       downmix/resample order equivalent), so mono<->stereo geometries
       resample at half the wider-geometry cost. */
    typedef void* AudioPcmResamplerHandle;

    /**
     * @brief Create a unified PCM resampler.
     * @param inRate Input sample rate, [8000, 384000]; may equal outRate
     *               (resampling is bypassed, only channel/format convert).
     * @param inChannel Input channel count, 1 (mono) or 2 (stereo).
     * @param inFormat Input sample format (one of the four AudioPcmFormat values).
     * @param outRate Output sample rate, [8000, 384000].
     * @param outChannel Output channel count, 1 or 2.
     * @param outFormat Output sample format.
     * @param quality 0~10; 1 = engine realtime-chain level (recommended),
     *                10 = highest. Steady-state added latency is 0 at any level.
     * @return Handle, or nullptr on invalid parameters.
     */
    AudioPcmResamplerHandle AudioPcmResamplerCreate(int32_t inRate, int32_t inChannel,
        AudioPcmFormat inFormat, int32_t outRate, int32_t outChannel, AudioPcmFormat outFormat,
        int32_t quality);

    /**
     * @brief Convert one block, streaming semantics. inFrameLen is frames
     *        (per channel); *outFrameCount receives the frames actually
     *        produced this call (the ratio's true yield, e.g. 220 or 221 for
     *        240 frames at 48k -> 44.1k; inFrameLen when rates are equal).
     *        outData capacity should be at least
     *        ceil(inFrameLen * outRate / inRate) + a few frames of margin.
     *        Handles are not locked: use one handle per thread.
     * @return int32_t AUDIO_PCM_ALGO_SUCCESS on success, negative error code otherwise.
     */
    int32_t AudioPcmResamplerProcess(AudioPcmResamplerHandle handle, const void* inData,
        int32_t inFrameLen, void* outData, int32_t outFrameCapacity, int32_t* outFrameCount);

    /**
     * @brief Release the resampler handle. Passing nullptr is a safe no-op.
     */
    void AudioPcmResamplerDestroy(AudioPcmResamplerHandle handle);

#ifdef __cplusplus
}
#endif

#endif