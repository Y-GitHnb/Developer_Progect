#pragma once
#include <Arduino.h>

namespace LoveConfig
{
	// 纪念日当天算第 1 天
	constexpr int firstYear = 2022, firstMonth = 10, firstDay = 12;

	// 两台设备共用，密码单独保存在 config/mqttSecrets.h
	constexpr char brokerUri[] = "mqtts://m8c33515.ala.cn-hangzhou.emqxsl.cn:8883";
	constexpr char pairName[] = "smalltv/v3/r1j5cpkany";
	constexpr char mqttUser[] = "esp32_tv";
	constexpr int keepAliveSeconds = 60;
	constexpr uint32_t retryMs = 10000, heartbeatMs = 25000, offlineMs = 75000, replyMs = 60000;
	constexpr uint32_t debounceMs = 15, holdMs = 1200, doubleMs = 235, toastMs = 2500, glowMs = 10000;

	// 标题与 Page 顺序一致。
	constexpr const char *titles[] = {"", "下班倒计时", "设备配对", "双人小屋", "心意卡片", "游戏大厅", "我们的纪念日", "屏幕亮度", "表盘主题"};

	// 与 loveLink.h 中 Signal 一一对应。前两项为心跳占位，勿调换顺序。
	// 爱心与灯效使用 RGB888，格式 0x红绿蓝。
	constexpr const char *names[] = {
		"", "", "已读", "我想你了", "抱抱我", "早安", "晚安", "记得喝水", "亲亲", "我下班啦",
		"玫红", "海蓝", "蜜糖", "石头", "剪刀", "布", "摇骰子", "喂食", "摸头", "陪玩"};
	constexpr uint32_t colors[] = {
		0, 0, 0x62efcc, 0xff5081, 0xff9167, 0xffc854, 0x977bff, 0x51bcff, 0xfa5598, 0xffb732,
		0xff4288, 0x18ceff, 0xffae32, 0xf2a65a, 0x5ce1e6, 0xa8e05f, 0xffd166, 0x5ee88a, 0xff7597, 0xffcc5c};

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
	constexpr char inboxText[] = "给你的信";
	constexpr char postText[] = "消息提示";
	constexpr char chooseText[] = "单击选择";
	constexpr char replyHint[] = "单击回复";
	constexpr char closeHint[] = "单击关闭";
	constexpr char clockHint[] = "单击返回时钟";
	constexpr char onlineText[] = "对方在线";
	constexpr char waitingText[] = "等待对方上线";
	constexpr char saveHint[] = "单击保存";
	constexpr char sendHint[] = "单击发送";
}
