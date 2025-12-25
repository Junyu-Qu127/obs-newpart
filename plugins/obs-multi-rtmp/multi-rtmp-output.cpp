/******************************************************************************
    多路RTMP输出实现
******************************************************************************/

#include "multi-rtmp-output.h"
#include <obs-module.h>
#include <obs-frontend-api.h>
#include <util/platform.h>
#include <util/config-file.h>

std::vector<std::shared_ptr<MultiRtmpOutput::OutputContext>> MultiRtmpOutput::outputs;
std::vector<std::shared_ptr<MultiRtmpTarget>> MultiRtmpOutput::targets;

void MultiRtmpOutput::RegisterOutput()
{
	blog(LOG_INFO, "[obs-multi-rtmp] 注册输出类型");
}

void MultiRtmpOutput::AddTarget(std::shared_ptr<MultiRtmpTarget> target)
{
	if (!target || target->id.empty()) {
		return;
	}
	
	// 检查是否已存在
	for (auto &t : targets) {
		if (t->id == target->id) {
			UpdateTarget(target);
			return;
		}
	}
	
	targets.push_back(target);
	CreateOutput(target);
	
	blog(LOG_INFO, "[obs-multi-rtmp] 添加推流目标: %s (%s)", 
		target->name.c_str(), target->platform.c_str());
}

void MultiRtmpOutput::RemoveTarget(const std::string &id)
{
	// 停止并移除输出
	for (auto it = outputs.begin(); it != outputs.end();) {
		if ((*it)->target->id == id) {
			StopOutput(*it);
			it = outputs.erase(it);
		} else {
			++it;
		}
	}
	
	// 移除目标
	for (auto it = targets.begin(); it != targets.end();) {
		if ((*it)->id == id) {
			blog(LOG_INFO, "[obs-multi-rtmp] 移除推流目标: %s", (*it)->name.c_str());
			it = targets.erase(it);
			break;
		} else {
			++it;
		}
	}
}

void MultiRtmpOutput::UpdateTarget(std::shared_ptr<MultiRtmpTarget> target)
{
	for (auto &t : targets) {
		if (t->id == target->id) {
			*t = *target;
			blog(LOG_INFO, "[obs-multi-rtmp] 更新推流目标: %s", target->name.c_str());
			
			// 更新对应的输出（如果正在运行，需要重启）
			for (auto &ctx : outputs) {
				if (ctx->target->id == target->id) {
					ctx->target = t;
					if (ctx->active) {
						blog(LOG_INFO, "[obs-multi-rtmp] 目标正在运行，需要重启才能应用更改");
						// 注意：这里不自动重启，需要用户手动停止再启动推流
					}
				}
			}
			break;
		}
	}
}

std::vector<std::shared_ptr<MultiRtmpTarget>> MultiRtmpOutput::GetTargets()
{
	return targets;
}

void MultiRtmpOutput::ClearAllTargets()
{
	targets.clear();
}

void MultiRtmpOutput::StartAllOutputs(obs_output_t *mainOutput)
{
	blog(LOG_INFO, "[obs-multi-rtmp] 启动所有推流输出，共 %d 个输出", (int)outputs.size());
	
	if (!mainOutput) {
		blog(LOG_ERROR, "[obs-multi-rtmp] 主推流output为空，无法启动");
		return;
	}
	
	// 从主推流获取编码器
	obs_encoder_t *videoEncoder = obs_output_get_video_encoder(mainOutput);
	obs_encoder_t *audioEncoder = obs_output_get_audio_encoder(mainOutput, 0);
	
	if (!videoEncoder) {
		blog(LOG_ERROR, "[obs-multi-rtmp] 无法从主推流获取视频编码器");
		return;
	}
	if (!audioEncoder) {
		blog(LOG_ERROR, "[obs-multi-rtmp] 无法从主推流获取音频编码器");
		return;
	}
	
	blog(LOG_INFO, "[obs-multi-rtmp] 成功获取主推流的编码器");
	blog(LOG_INFO, "[obs-multi-rtmp] 视频编码器: %s", obs_encoder_get_name(videoEncoder));
	blog(LOG_INFO, "[obs-multi-rtmp] 音频编码器: %s", obs_encoder_get_name(audioEncoder));
	
	int started = 0;
	for (auto &ctx : outputs) {
		if (ctx->target->enabled) {
			if (!ctx->active) {
				blog(LOG_INFO, "[obs-multi-rtmp] 正在启动: %s", ctx->target->name.c_str());
				StartOutput(ctx, videoEncoder, audioEncoder);
				started++;
			} else {
				blog(LOG_INFO, "[obs-multi-rtmp] 已经在运行: %s", ctx->target->name.c_str());
			}
		} else {
			blog(LOG_INFO, "[obs-multi-rtmp] 跳过未启用的目标: %s", ctx->target->name.c_str());
		}
	}
	
	blog(LOG_INFO, "[obs-multi-rtmp] 成功启动 %d 个推流", started);
}

void MultiRtmpOutput::StopAllOutputs()
{
	blog(LOG_INFO, "[obs-multi-rtmp] 停止所有推流输出");
	
	for (auto &ctx : outputs) {
		if (ctx->active) {
			StopOutput(ctx);
		}
	}
}

void MultiRtmpOutput::ClearAllOutputs()
{
	StopAllOutputs();
	outputs.clear();
}

void MultiRtmpOutput::CreateOutput(std::shared_ptr<MultiRtmpTarget> target)
{
	blog(LOG_INFO, "[obs-multi-rtmp] 开始创建输出: %s", target->name.c_str());
	
	auto ctx = std::make_shared<OutputContext>();
	ctx->target = target;
	
	// 创建service对象（rtmp_output需要service）
	obs_data_t *serviceSettings = obs_data_create();
	obs_data_set_string(serviceSettings, "service", "Custom");
	obs_data_set_string(serviceSettings, "server", target->server.c_str());
	obs_data_set_string(serviceSettings, "key", target->key.c_str());
	
	ctx->service = obs_service_create("rtmp_custom", 
		(target->name + "_service").c_str(), serviceSettings, nullptr);
	obs_data_release(serviceSettings);
	
	if (!ctx->service) {
		blog(LOG_ERROR, "[obs-multi-rtmp] 创建service失败: %s", target->name.c_str());
		return;
	}
	blog(LOG_INFO, "[obs-multi-rtmp] Service创建成功: %s", target->name.c_str());
	
	// 创建输出
	obs_data_t *settings = obs_data_create();
	obs_data_set_string(settings, "bind_ip", "default");
	
	ctx->output = obs_output_create("rtmp_output", target->name.c_str(), settings, nullptr);
	obs_data_release(settings);
	
	if (!ctx->output) {
		blog(LOG_ERROR, "[obs-multi-rtmp] 创建RTMP输出失败: %s", target->name.c_str());
		obs_service_release(ctx->service);
		return;
	}
	blog(LOG_INFO, "[obs-multi-rtmp] RTMP输出创建成功: %s", target->name.c_str());
	
	// 设置service到output
	obs_output_set_service(ctx->output, ctx->service);
	blog(LOG_INFO, "[obs-multi-rtmp] Service已设置到output");
	
	// 注意: 编码器会在StartOutput时设置
	// 这里不创建编码器，而是使用OBS主推流的编码器
	
	outputs.push_back(ctx);
	blog(LOG_INFO, "[obs-multi-rtmp] 输出上下文创建完成: %s", target->name.c_str());
}

void MultiRtmpOutput::StartOutput(std::shared_ptr<OutputContext> ctx, obs_encoder_t *videoEnc, obs_encoder_t *audioEnc)
{
	if (!ctx || !ctx->output || ctx->active) {
		blog(LOG_WARNING, "[obs-multi-rtmp] 无法启动输出: 参数无效或已启动");
		return;
	}
	
	if (!videoEnc || !audioEnc) {
		blog(LOG_ERROR, "[obs-multi-rtmp] 编码器参数为空");
		return;
	}
	
	blog(LOG_INFO, "[obs-multi-rtmp] 开始启动推流: %s", ctx->target->name.c_str());
	blog(LOG_INFO, "[obs-multi-rtmp] 服务器: %s", ctx->target->server.c_str());
	blog(LOG_INFO, "[obs-multi-rtmp] 推流码长度: %d", (int)ctx->target->key.length());
	
	// Service已经在CreateOutput时设置好了，包含server和key信息
	// 不需要再设置URL
	
	// 为这个output创建独立的编码器，使用与主推流相同的设置
	blog(LOG_INFO, "[obs-multi-rtmp] 创建独立编码器（使用主推流设置）");
	
	// 获取主推流编码器的设置
	obs_data_t *videoSettings = obs_encoder_get_settings(videoEnc);
	obs_data_t *audioSettings = obs_encoder_get_settings(audioEnc);
	
	// 创建视频编码器
	const char *videoCodecId = obs_encoder_get_id(videoEnc);
	ctx->videoEncoder = obs_video_encoder_create(videoCodecId,
		(ctx->target->name + "_video").c_str(), videoSettings, nullptr);
	
	if (!ctx->videoEncoder) {
		blog(LOG_ERROR, "[obs-multi-rtmp] 创建视频编码器失败");
		obs_data_release(videoSettings);
		obs_data_release(audioSettings);
		return;
	}
	
	// 设置视频源
	obs_encoder_set_video(ctx->videoEncoder, obs_get_video());
	
	// 更新编码器设置（重要！确保设置生效）
	obs_encoder_update(ctx->videoEncoder, videoSettings);
	obs_data_release(videoSettings);
	
	blog(LOG_INFO, "[obs-multi-rtmp] 视频编码器创建成功: %s", videoCodecId);
	
	// 创建音频编码器
	const char *audioCodecId = obs_encoder_get_id(audioEnc);
	ctx->audioEncoder = obs_audio_encoder_create(audioCodecId,
		(ctx->target->name + "_audio").c_str(), audioSettings, 0, nullptr);
	
	if (!ctx->audioEncoder) {
		blog(LOG_ERROR, "[obs-multi-rtmp] 创建音频编码器失败");
		obs_encoder_release(ctx->videoEncoder);
		ctx->videoEncoder = nullptr;
		obs_data_release(audioSettings);
		return;
	}
	
	// 设置音频源
	obs_encoder_set_audio(ctx->audioEncoder, obs_get_audio());
	
	// 更新编码器设置（重要！确保设置生效）
	obs_encoder_update(ctx->audioEncoder, audioSettings);
	obs_data_release(audioSettings);
	
	blog(LOG_INFO, "[obs-multi-rtmp] 音频编码器创建成功: %s", audioCodecId);
	
	// 设置编码器到输出
	obs_output_set_video_encoder(ctx->output, ctx->videoEncoder);
	obs_output_set_audio_encoder(ctx->output, ctx->audioEncoder, 0);
	
	blog(LOG_INFO, "[obs-multi-rtmp] 编码器已设置，准备启动...");
	
	// 检查编码器是否正确绑定
	obs_encoder_t *testVideo = obs_output_get_video_encoder(ctx->output);
	obs_encoder_t *testAudio = obs_output_get_audio_encoder(ctx->output, 0);
	blog(LOG_INFO, "[obs-multi-rtmp] 验证编码器: video=%p, audio=%p", testVideo, testAudio);
	
	// 检查output是否可以启动
	uint32_t flags = obs_output_get_flags(ctx->output);
	blog(LOG_INFO, "[obs-multi-rtmp] Output flags: 0x%x", flags);
	
	// 检查output是否处于活动状态
	bool outputActive = obs_output_active(ctx->output);
	blog(LOG_INFO, "[obs-multi-rtmp] Output active状态: %s", outputActive ? "是" : "否");
	
	// 启动输出
	blog(LOG_INFO, "[obs-multi-rtmp] 调用obs_output_start...");
	bool started = obs_output_start(ctx->output);
	blog(LOG_INFO, "[obs-multi-rtmp] obs_output_start返回: %s", started ? "true" : "false");
	
	if (started) {
		ctx->active = true;
		blog(LOG_INFO, "[obs-multi-rtmp] ✓ 启动推流成功: %s -> %s", 
			ctx->target->name.c_str(), ctx->target->server.c_str());
	} else {
		const char *error = obs_output_get_last_error(ctx->output);
		blog(LOG_ERROR, "[obs-multi-rtmp] ✗ 启动推流失败: %s", ctx->target->name.c_str());
		blog(LOG_ERROR, "[obs-multi-rtmp] 错误信息: %s", error ? error : "未知错误");
		blog(LOG_ERROR, "[obs-multi-rtmp] 推流地址: %s", ctx->target->server.c_str());
		
		// 检查编码器状态
		blog(LOG_ERROR, "[obs-multi-rtmp] 视频编码器活动: %s", 
			obs_encoder_active(ctx->videoEncoder) ? "是" : "否");
		blog(LOG_ERROR, "[obs-multi-rtmp] 音频编码器活动: %s", 
			obs_encoder_active(ctx->audioEncoder) ? "是" : "否");
		
		// 清理编码器
		obs_encoder_release(ctx->videoEncoder);
		obs_encoder_release(ctx->audioEncoder);
		ctx->videoEncoder = nullptr;
		ctx->audioEncoder = nullptr;
	}
}

void MultiRtmpOutput::StopOutput(std::shared_ptr<OutputContext> ctx)
{
	if (!ctx || !ctx->output || !ctx->active) {
		return;
	}
	
	obs_output_stop(ctx->output);
	ctx->active = false;
	
	// 清理编码器
	if (ctx->videoEncoder) {
		obs_encoder_release(ctx->videoEncoder);
		ctx->videoEncoder = nullptr;
	}
	if (ctx->audioEncoder) {
		obs_encoder_release(ctx->audioEncoder);
		ctx->audioEncoder = nullptr;
	}
	
	blog(LOG_INFO, "[obs-multi-rtmp] 停止推流: %s", ctx->target->name.c_str());
}


