/******************************************************************************
    多平台多路直播插件
    作者: OBS Studio
    版权: GPL-2.0
******************************************************************************/

#include <obs-module.h>
#include <obs-frontend-api.h>
#include <QAction>
#include <QMainWindow>
#include "multi-rtmp-config.h"
#include "multi-rtmp-output.h"

OBS_DECLARE_MODULE()
OBS_MODULE_USE_DEFAULT_LOCALE("obs-multi-rtmp", "zh-CN")

MODULE_EXPORT const char *obs_module_description(void)
{
	return "多平台多路直播插件";
}

MultiRtmpConfig *configDialog = nullptr;

void OnFrontendEvent(enum obs_frontend_event event, void *data)
{
	if (event == OBS_FRONTEND_EVENT_STREAMING_STARTED) {
		blog(LOG_INFO, "[obs-multi-rtmp] 检测到OBS推流已启动");
		auto targets = MultiRtmpOutput::GetTargets();
		blog(LOG_INFO, "[obs-multi-rtmp] 当前配置了 %d 个推流目标", (int)targets.size());
		
		// 获取OBS主推流的output
		obs_output_t *mainOutput = obs_frontend_get_streaming_output();
		if (mainOutput) {
			blog(LOG_INFO, "[obs-multi-rtmp] 成功获取主推流output");
			MultiRtmpOutput::StartAllOutputs(mainOutput);
		} else {
			blog(LOG_ERROR, "[obs-multi-rtmp] 无法获取主推流output");
		}
	} else if (event == OBS_FRONTEND_EVENT_STREAMING_STOPPED) {
		blog(LOG_INFO, "[obs-multi-rtmp] 检测到OBS停止推流事件");
		MultiRtmpOutput::StopAllOutputs();
	}
}

void ShowMultiRtmpConfig()
{
	if (!configDialog) {
		QMainWindow *mainWindow = (QMainWindow *)obs_frontend_get_main_window();
		configDialog = new MultiRtmpConfig(mainWindow);
	}
	configDialog->show();
	configDialog->raise();
}

bool obs_module_load(void)
{
	blog(LOG_INFO, "[obs-multi-rtmp] 插件已加载");

	// 注册输出类型
	MultiRtmpOutput::RegisterOutput();

	// 添加前端菜单
	QMainWindow *mainWindow = (QMainWindow *)obs_frontend_get_main_window();
	if (mainWindow) {
		QAction *action = (QAction *)obs_frontend_add_tools_menu_qaction(
			obs_module_text("MultiRtmpConfig"));
		action->connect(action, &QAction::triggered, ShowMultiRtmpConfig);
	}

	// 监听前端事件
	obs_frontend_add_event_callback(OnFrontendEvent, nullptr);

	return true;
}

void obs_module_unload(void)
{
	blog(LOG_INFO, "[obs-multi-rtmp] 插件已卸载");
	MultiRtmpOutput::StopAllOutputs();
	MultiRtmpOutput::ClearAllOutputs();
	
	if (configDialog) {
		delete configDialog;
		configDialog = nullptr;
	}
}

