#pragma once
#include <Arduino.h>

namespace LoveConfig
{
	// 纪念日当天算第 1 天
	constexpr int firstYear = 2022, firstMonth = 10, firstDay = 12;

	// 两台设备共用，密码单独保存在 include/mqttSecrets.h
	constexpr char brokerUri[] = "mqtts://m8c33515.ala.cn-hangzhou.emqxsl.cn:8883";
	constexpr char pairName[] = "smalltv/v3/r1j5cpkany";
	constexpr char mqttUser[] = "esp32_tv";
	constexpr int keepAliveSeconds = 60;
	constexpr uint32_t retryMs = 10000, heartbeatMs = 25000, offlineMs = 75000, replyMs = 60000;
	constexpr uint32_t debounceMs = 25, holdMs = 1200, doubleMs = 320, toastMs = 2500, glowMs = 10000;

	// 屏幕主题色为 RGB565。标题与 Page 顺序一致。
	constexpr uint16_t bg = 0x0864, muted = 0x9519, borderColor = 0x31cb, hintColor = 0x7efb;
	constexpr uint16_t onlineColor = 0x57d5, waitingColor = 0xFDA0, dotColor = 0xFE19, textColor = 0xffff;
	constexpr const char *titles[] = {"", "我们的纪念日", "心意卡片", "互动灯光", "设备配对", "屏幕亮度"};

	// 与 loveLink.h 中 Signal 一一对应。前两项为心跳占位，勿调换顺序。
	// 爱心与灯效使用 RGB888，格式 0x红绿蓝。
	constexpr const char *names[] = {
		"", "", "已读", "我想你了", "抱抱我", "早安", "晚安", "记得喝水", "亲亲", "玫红", "海蓝", "蜜糖"};
	constexpr uint32_t colors[] = {
		0, 0, 0x62efcc, 0xff5081, 0xff9167, 0xffc854, 0x977bff, 0x51bcff, 0xfa5598, 0xff4288, 0x18ceff, 0xffae32};

	// 界面提示，建议每行不超过 9 个汉字
	constexpr char readNotice[] = "对方已读";
	constexpr char noReply[] = "暂未回复";
	constexpr char offlineText[] = "服务未连接";
	constexpr char sentText[] = "已发送等待回复";
	constexpr char failText[] = "回复失败";
	constexpr char bothText[] = "双方已读";
	constexpr char replyText[] = "已回复";
	constexpr char saveError[] = "保存失败";
	constexpr char syncText[] = "正在校时";
	constexpr char dayUnit[] = "天";
	constexpr char inboxText[] = "给你的信";
	constexpr char postText[] = "消息提示";
	constexpr char chooseText[] = "单击选择";
	constexpr char replyHint[] = "单击回复";
	constexpr char closeHint[] = "单击关闭";
	constexpr char clockHint[] = "单击返回时钟";
	constexpr char deviceB[] = "设备 B";
	constexpr char deviceA[] = "设备 A";
	constexpr char onlineText[] = "对方在线";
	constexpr char waitingText[] = "等待对方上线";
	constexpr char autoText[] = "自动亮度";
	constexpr char restartHint[] = "保存并重启";
	constexpr char saveHint[] = "单击保存";
	constexpr char sendHint[] = "单击发送";
}
