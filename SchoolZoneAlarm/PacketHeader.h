#pragma once

#pragma pack(push, 1)
enum class Type_PacketType
{
	IF_16_Unexpected_Situation_Status_Noti = (unsigned char)16
};

enum class Type_Alert
{
	None = (unsigned char)0,
	Caution = (unsigned char)1,
	Warning = (unsigned char)2
};

enum class Type_PredictionTime
{
	Result_OK = (unsigned char)0,
	Appear_1Sec = (unsigned char)1,
	Appear_2Sec = (unsigned char)2,
	Appear_3Sec = (unsigned char)3
};

// Header Message
#define PKTLEN_HEADER 10 // 10 bytes
typedef struct _tagPktHeader
{
	Type_PacketType PacketType;			// messageType, 1byte
	unsigned short PacketID;			// Packet ID 0~65535
	unsigned short CRC16;				// reserved
	unsigned short PacketLen;			// header + payload message : max 65535
	unsigned char FragmentationFlag;	// 0 : smaller than MTU size  1: greater than MTU size
	unsigned char NumOfFragmentation;	// number of fragmetation
	unsigned char FragmentaionID;		// fragmentation sequence ID(current fragmentation number)
}PktHeader;

// IF_16_Unexpected_Situation_Status_Noti
#define PKTLEN_UNEXPECTED_SITUATION_STATUS 2 // 2 bytes
typedef struct _tagPayload_Unexpected_Situation_Status_Noti
{	
	Type_Alert alert;						// 1bytes
	Type_PredictionTime prediction_time;    // 1bytes
}Payload_Unexpected_Situation_Status_Noti;

#pragma pack(pop)

