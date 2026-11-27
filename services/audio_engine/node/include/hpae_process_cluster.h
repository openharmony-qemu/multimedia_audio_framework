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

#ifndef HPAE_PROCESS_CLUSTER_H
#define HPAE_PROCESS_CLUSTER_H
#include "hpae_mixer_node.h"
#include "hpae_audio_format_converter_node.h"
#include "hpae_gain_node.h"
#include "hpae_render_effect_node.h"
#include "hpae_loudness_gain_node.h"
#include "hpae_session_effect_node.h"

namespace OHOS {
namespace AudioStandard {
namespace HPAE {

enum class SessionEffectCleanupMode {
    DROP_AND_DISABLE,
    DETACH_FOR_RELOAD,
};

class HpaeProcessCluster : public OutputNode<HpaePcmBuffer*>, public InputNode<HpaePcmBuffer*> {
public:
    HpaeProcessCluster(HpaeNodeInfo nodeInfo, HpaeSinkInfo &sinkInfo);
    virtual ~HpaeProcessCluster();
    virtual void DoProcess() override;
    virtual bool Reset() override;
    virtual bool ResetAll() override;
    std::shared_ptr<HpaeNode> GetSharedInstance() override;
    OutputPort<HpaePcmBuffer *> *GetOutputPort() override;
    void Connect(const std::shared_ptr<OutputNode<HpaePcmBuffer *>> &preNode) override;
    void DisConnect(const std::shared_ptr<OutputNode<HpaePcmBuffer *>> &preNode) override;
    int32_t GetGainNodeCount();
    int32_t GetConverterNodeCount();
    int32_t GetMixerConverterNodeCount();
    int32_t GetLoudnessGainNodeCount();
    int32_t GetPreOutNum();
    int32_t AudioRendererCreate(HpaeNodeInfo &nodeInfo, const HpaeSinkInfo &sinkInfo);
    int32_t HandleRendererStart(HpaeNodeInfo &nodeInfo, const HpaeSinkInfo &sinkInfo);
    int32_t AudioRendererStart(HpaeNodeInfo &nodeInfo, const HpaeSinkInfo &sinkInfo);
    int32_t HandleRendererStop(HpaeNodeInfo &nodeInfo, const HpaeSinkInfo &sinkInfo);
    int32_t AudioRendererStop(HpaeNodeInfo &nodeInfo, const HpaeSinkInfo &sinkInfo);
    int32_t AudioRendererRelease(HpaeNodeInfo &nodeInfo, const HpaeSinkInfo &sinkInfo);
    void ExecuteDeferredStop();
    bool ExecuteDeferredStopFor(uint32_t sessionId);
    bool HasDeferredStop() const { return hasPendingStop_; }
    uint32_t GetDeferredStopSessionId() const { return pendingStopSessionId_; }
    std::shared_ptr<HpaeGainNode> GetGainNodeById(uint32_t id) const;
    std::shared_ptr<HpaeAudioFormatConverterNode> GetConverterNodeById(uint32_t id) const;
    std::shared_ptr<HpaeAudioFormatConverterNode> GetMixerConverterNodeById(uint32_t sessionId) const;
    void SetConnectedFlag(bool flag);
    bool GetConnectedFlag() const;
    int32_t SetupAudioLimiter();
    int32_t SetLoudnessGain(uint32_t sessionId, float loudnessGain);
    void DisConnectMixerNode();
    void InitEffectBuffer(const uint32_t sessionId);
    uint64_t GetLatency(uint32_t sessionId);
    // Effect-chain latency of the deferred-stop session; 0 when no stop is pending
    uint64_t GetLatency();
    int32_t CreateNodes(const std::shared_ptr<OutputNode<HpaePcmBuffer *>> &preNode);
    int32_t DestroyNodes(uint32_t sessionId,
        SessionEffectCleanupMode mode = SessionEffectCleanupMode::DROP_AND_DISABLE);
    int32_t CheckNodes(uint32_t sessionId);
    void Flush(uint32_t sessionId);
    // Reset the effect chain for the deferred-stop session (before ExecuteDeferredStop consumes it)
    void Flush();

    // Session Effect management
    int32_t CreateSessionEffectNode(uint32_t sessionId, const std::string &effectName,
        std::shared_ptr<IEffectInstance> instance, const AudioEffectConfig &config,
        bool aissSwitchEnabled = false);
    // Synchronous immediate destroy (Begin+Finalize in one call; no smooth-close opportunity).
    int32_t DestroySessionEffectNode(uint32_t sessionId, uint64_t &outLatency);
    // Two-phase smooth close: Begin enters STOPPING (node stays in map) and returns the combined
    // SE+upstream-converter latency + a weak identity handle; Finalize (next queue cycle) does the
    // identity-checked disconnect+drop+erase. pendingInstance drives same-instance handoff.
    int32_t BeginDestroySessionEffectNode(uint32_t sessionId, uint64_t &outLatency,
        std::weak_ptr<HpaeSessionEffectNode> &outWeakNode);
    bool FinalizeDestroySessionEffectNode(uint32_t sessionId,
        const std::weak_ptr<HpaeSessionEffectNode> &closingNode,
        std::shared_ptr<IEffectInstance> pendingInstance);
    bool IsSessionEffectNodeStopping(uint32_t sessionId) const;
    bool HasSessionEffectNode(uint32_t sessionId) const;
    int32_t SessionEffectStart(uint32_t sessionId);
    int32_t SessionEffectFlush(uint32_t sessionId);
    int32_t SessionEffectPause(uint32_t sessionId);
    void SessionEffectPrepareMoveStream(uint32_t sessionId);
    int32_t SetSessionEffectParameter(uint32_t sessionId, int32_t type, float value);
    std::shared_ptr<HpaeSessionEffectNode> GetSessionEffectNode(uint32_t sessionId) const;
    std::shared_ptr<HpaeLoudnessGainNode> GetLoudnessGainNode(uint32_t sessionId) const;
    std::shared_ptr<HpaeRenderEffectNode> GetRenderEffectNode() const;
    void SetCollaborationStateToMixNode(CollaborationState isCollaborationEnabled);
    void SetDelayCountToEffectNode(int32_t delayCount);
    void SetCollabDoFade(bool fadeOutState);
    void SetStopRunningState(bool stopRunning);

private:
    void ConnectMixerNode();
    void ClearDeferredStop();
    void CreateGainNode(uint32_t sessionId, const HpaeNodeInfo &preNodeInfo);
    void CreateConverterNode(uint32_t sessionId, const HpaeNodeInfo &preNodeInfo);
    void CreateMixerConverterNode(uint32_t sessionId, const HpaeNodeInfo &preNodeInfo);
    void CreateConverterNodeInto(std::unordered_map<uint32_t,
        std::shared_ptr<HpaeAudioFormatConverterNode>> &nodeMap, uint32_t sessionId,
        const HpaeNodeInfo &preNodeInfo, INodeFormatInfoCallback &formatQuery);
    void CreateLoudnessGainNode(uint32_t sessionId, const HpaeNodeInfo &preNodeInfo);
    bool CheckNeedNotifyEffectNode(const HpaeSinkInfo &sinkInfo);
    // Position-specific format policies: algo side answers per-session needs and falls back to
    // the mixer entry format; mix side answers the cluster-uniform mixer entry format
    int32_t QueryAlgoInputFormat(uint32_t sessionId, AudioBasicFormat &basicFormat);
    int32_t QueryMixInputFormat(uint32_t sessionId, AudioBasicFormat &basicFormat);

    // Binds one cluster query to the generic converter callback contract
    class FormatQueryAdapter final : public INodeFormatInfoCallback {
    public:
        using Query = int32_t (HpaeProcessCluster::*)(uint32_t, AudioBasicFormat &);
        FormatQueryAdapter(HpaeProcessCluster &owner, Query query) : owner_(owner), query_(query) {}
        int32_t GetNodeInputFormatInfo(uint32_t sessionId, AudioBasicFormat &basicFormat) override
        {
            return (owner_.*query_)(sessionId, basicFormat);
        }
    private:
        HpaeProcessCluster &owner_;
        Query query_;
    };

    std::shared_ptr<HpaeMixerNode> mixerNode_;
    std::shared_ptr<HpaeRenderEffectNode> renderEffectNode_ = nullptr;
    std::shared_ptr<HpaeRenderEffectNode> renderNoneEffectNode_ = nullptr;
    // adapters are declared before the node maps so reverse-order destruction releases the
    // converters (which hold raw callback pointers into the adapters) before the adapters die
    FormatQueryAdapter algoFormatQuery_{*this, &HpaeProcessCluster::QueryAlgoInputFormat};
    FormatQueryAdapter mixFormatQuery_{*this, &HpaeProcessCluster::QueryMixInputFormat};
    std::unordered_map<uint32_t, std::shared_ptr<HpaeAudioFormatConverterNode>> idConverterMap_;
    std::unordered_map<uint32_t, std::shared_ptr<HpaeAudioFormatConverterNode>> idMixerConverterMap_;
    std::unordered_map<uint32_t, std::shared_ptr<HpaeGainNode>> idGainMap_;
    std::unordered_map<uint32_t, std::shared_ptr<HpaeLoudnessGainNode>> idLoudnessGainNodeMap_;
    std::unordered_map<uint32_t, std::shared_ptr<HpaeSessionEffectNode>> idSessionEffectMap_;
    HpaeSinkInfo sinkInfo_;
    bool isConnectedToOutputCluster = false;
    bool hasPendingStop_ = false;
    uint32_t pendingStopSessionId_ = 0;
    HpaeNodeInfo pendingStopNodeInfo_ {};
};
}  // namespace HPAE
}  // namespace AudioStandard
}  // namespace OHOS
#endif // HPAE_PROCESS_CLUSTER_H
