/******************************************************************************
    多路RTMP输出管理器
******************************************************************************/

#pragma once

#include <obs.hpp>
#include <string>
#include <vector>
#include <memory>

struct MultiRtmpTarget {
	std::string id;
	std::string name;
	std::string platform;
	std::string server;
	std::string key;
	std::string videoEncoder;
	std::string audioEncoder;
	int videoBitrate;
	int audioBitrate;
	bool enabled;
	
	MultiRtmpTarget()
		: videoBitrate(2500),
		  audioBitrate(160),
		  enabled(true)
	{
	}
};

class MultiRtmpOutput {
private:
	struct OutputContext {
		std::shared_ptr<MultiRtmpTarget> target;
		OBSOutput output;
		OBSService service;
		OBSEncoder videoEncoder;
		OBSEncoder audioEncoder;
		bool active;
		
		OutputContext() : active(false) {}
	};

	static std::vector<std::shared_ptr<OutputContext>> outputs;
	static std::vector<std::shared_ptr<MultiRtmpTarget>> targets;
	
public:
	static void RegisterOutput();
	static void AddTarget(std::shared_ptr<MultiRtmpTarget> target);
	static void RemoveTarget(const std::string &id);
	static void UpdateTarget(std::shared_ptr<MultiRtmpTarget> target);
	static std::vector<std::shared_ptr<MultiRtmpTarget>> GetTargets();
	static void ClearAllTargets();
	
	static void StartAllOutputs(obs_output_t *mainOutput);
	static void StopAllOutputs();
	static void ClearAllOutputs();
	
private:
	static void CreateOutput(std::shared_ptr<MultiRtmpTarget> target);
	static void StartOutput(std::shared_ptr<OutputContext> ctx, obs_encoder_t *videoEnc, obs_encoder_t *audioEnc);
	static void StopOutput(std::shared_ptr<OutputContext> ctx);
};


