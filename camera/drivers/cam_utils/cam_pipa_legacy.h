/* SPDX-License-Identifier: GPL-2.0-only */
#ifndef CAM_PIPA_LEGACY_H
#define CAM_PIPA_LEGACY_H

#ifdef __KERNEL__
#include <linux/errno.h>
#include <linux/string.h>
#else
#include <errno.h>
#include <string.h>
#include <stddef.h>
#endif
#include <media/cam_sensor.h>
#include <media/cam_req_mgr.h>
#include <media/cam_isp.h>

struct cam_pipa_error_wire {
	__u32 error_type;
	__u32 request_id;
	__s32 device_hdl;
	__s32 link_hdl;
	__u64 resource_size;
};

struct cam_pipa_event_wire {
	__s32 session_hdl;
	__s32 reserved;
	union {
		struct cam_pipa_error_wire err_msg;
		struct cam_req_mgr_frame_msg frame_msg;
		struct cam_req_mgr_custom_msg custom_msg;
	} u;
};

static inline int cam_pipa_encode_event(const struct cam_req_mgr_message *info,
	__u32 id, struct cam_pipa_event_wire *wire)
{
	memset(wire, 0, sizeof(*wire));
	wire->session_hdl = info->session_hdl;
	switch (id) {
	case V4L_EVENT_CAM_REQ_MGR_SOF:
	case V4L_EVENT_CAM_REQ_MGR_SOF_BOOT_TS:
		wire->u.frame_msg = info->u.frame_msg;
		wire->u.frame_msg.reserved = 0;
		break;
	case V4L_EVENT_CAM_REQ_MGR_ERROR:
		wire->u.err_msg.error_type = info->u.err_msg.error_type;
		wire->u.err_msg.request_id = info->u.err_msg.request_id;
		wire->u.err_msg.device_hdl = info->u.err_msg.device_hdl;
		wire->u.err_msg.link_hdl = info->u.err_msg.link_hdl;
		wire->u.err_msg.resource_size = info->u.err_msg.resource_size;
		break;
	case V4L_EVENT_CAM_REQ_MGR_CUSTOM_EVT:
		wire->u.custom_msg.custom_type = info->u.custom_msg.custom_type;
		wire->u.custom_msg.request_id = info->u.custom_msg.request_id;
		wire->u.custom_msg.frame_id = info->u.custom_msg.frame_id;
		wire->u.custom_msg.timestamp = info->u.custom_msg.timestamp;
		wire->u.custom_msg.link_hdl = info->u.custom_msg.link_hdl;
		wire->u.custom_msg.custom_data = info->u.custom_msg.custom_data;
		break;
	default:
		return -EOPNOTSUPP;
	}
	return 0;
}

struct cam_pipa_isp_cap_wire {
	struct cam_iommu_handle device_iommu;
	struct cam_iommu_handle cdm_iommu;
	__s32 num_dev;
	__u32 reserved;
	struct cam_isp_dev_cap_info dev_caps[5];
};

static inline int cam_pipa_encode_isp_caps(const struct cam_isp_query_cap_cmd *info,
	struct cam_pipa_isp_cap_wire *wire)
{
	int i;
	unsigned int j;

	if (info->num_dev < 0 || info->num_dev > CAM_ISP_HW_MAX)
		return -EOVERFLOW;
	memset(wire, 0, sizeof(*wire));
	wire->device_iommu = info->device_iommu;
	wire->cdm_iommu = info->cdm_iommu;
	/* Legacy pipa reports individual full IFEs, not grouped IFE/CSID
	 * capabilities with num_hw in a formerly reserved field.
	 */
	for (i = 0; i < info->num_dev; i++) {
		if (info->dev_caps[i].hw_type != CAM_ISP_HW_IFE)
			continue;
		if (info->dev_caps[i].num_hw > 5U - (unsigned int)wire->num_dev)
			return -EOVERFLOW;
		for (j = 0; j < info->dev_caps[i].num_hw; j++) {
			wire->dev_caps[wire->num_dev] = info->dev_caps[i];
			wire->dev_caps[wire->num_dev++].num_hw = 0;
		}
	}
	return wire->num_dev ? 0 : -ENODEV;
}

struct cam_pipa_link_v2_wire {
	__s32 session_hdl;
	__u32 num_devices;
	__s32 dev_hdls[182];
	__s32 link_hdl;
};

struct cam_pipa_link_control_wire {
	__s32 ops;
	__s32 session_hdl;
	__s32 num_links;
	__s32 reserved;
	__s32 link_hdls[2];
};

static inline int cam_pipa_decode_link_v2(const struct cam_pipa_link_v2_wire *wire,
	struct cam_req_mgr_ver_info *info)
{
	if (!wire->num_devices || wire->num_devices > 182)
		return -EINVAL;
	memset(info, 0, sizeof(*info));
	info->u.link_info_v2.session_hdl = wire->session_hdl;
	info->u.link_info_v2.num_devices = wire->num_devices;
	memcpy(info->u.link_info_v2.dev_hdls, wire->dev_hdls,
		wire->num_devices * sizeof(wire->dev_hdls[0]));
	info->u.link_info_v2.link_hdl = wire->link_hdl;
	return 0;
}

static inline int cam_pipa_decode_link_control(
	const struct cam_pipa_link_control_wire *wire,
	struct cam_req_mgr_link_control *info)
{
	if (wire->num_links <= 0 || wire->num_links > 2)
		return -EINVAL;
	memset(info, 0, sizeof(*info));
	info->ops = wire->ops;
	info->session_hdl = wire->session_hdl;
	info->num_links = wire->num_links;
	memcpy(info->link_hdls, wire->link_hdls, sizeof(wire->link_hdls));
	return 0;
}

struct cam_pipa_flash_wire {
	__u32 count;
	__u8 opcode;
	__u8 cmd_type;
	__u16 reserved;
	__u32 led_current_ma[3];
} __attribute__((packed));

struct cam_pipa_rer_wire {
	__u32 count;
	__u8 opcode;
	__u8 cmd_type;
	__u16 num_iteration;
	__u32 led_on_delay_ms;
	__u32 led_off_delay_ms;
	__u32 led_current_ma[3];
} __attribute__((packed));

static inline int cam_pipa_decode_rer(const void *data, size_t len,
	struct cam_flash_set_rer *info)
{
	struct cam_pipa_rer_wire wire;
	unsigned int i;

	if (len < sizeof(wire))
		return -EINVAL;
	memcpy(&wire, data, sizeof(wire));
	if (wire.count > CAM_FLASH_MAX_LED_TRIGGERS)
		return -EINVAL;
	/* Internal frame settings store delays in 16 bits. Never wrap them. */
	if (wire.led_on_delay_ms > 65535 || wire.led_off_delay_ms > 65535)
		return -ERANGE;
	memset(info, 0, sizeof(*info));
	info->count = wire.count;
	info->opcode = wire.opcode;
	info->cmd_type = wire.cmd_type;
	info->num_iteration = wire.num_iteration;
	info->led_on_delay_ms = wire.led_on_delay_ms;
	info->led_off_delay_ms = wire.led_off_delay_ms;
	for (i = 0; i < wire.count; i++)
		info->led_current_ma[i] = wire.led_current_ma[i];
	return 0;
}

struct cam_pipa_flash_cap_wire {
	__u32 slot_info;
	__u32 max_current_flash[3];
	__u32 max_duration_flash[3];
	__u32 max_current_torch[3];
} __attribute__((packed));

static inline int cam_pipa_decode_flash(const void *data, size_t len,
	struct cam_flash_set_on_off *info)
{
	struct cam_pipa_flash_wire wire;
	unsigned int i;

	if (len < sizeof(wire))
		return -EINVAL;
	memcpy(&wire, data, sizeof(wire));
	if (wire.count > CAM_FLASH_MAX_LED_TRIGGERS)
		return -EINVAL;
	/* Legacy OFF/LOW/HIGH only; no timing fields exist in this packet. */
	if (wire.opcode < 1 || wire.opcode > 3)
		return -EOPNOTSUPP;
	memset(info, 0, sizeof(*info));
	info->count = wire.count;
	info->opcode = wire.opcode;
	info->cmd_type = wire.cmd_type;
	for (i = 0; i < wire.count; i++)
		info->led_current_ma[i] = wire.led_current_ma[i];
	return 0;
}

/* Wire layouts from pipa HyperOS4.0-404-stable, not native driver state. */
struct cam_pipa_csiphy_wire {
	__u16 lane_mask;
	__u16 lane_assign;
	__u8 csiphy_3phase;
	__u8 combo_mode;
	__u8 lane_cnt;
	__u8 secure_mode;
	__u64 settle_time;
	__u64 data_rate;
	__u32 mipi_flags;
	__u32 reserved;
} __attribute__((packed));

static inline int cam_pipa_decode_csiphy(const void *data, size_t len,
	struct cam_csiphy_info *info, __u8 *phase)
{
	struct cam_pipa_csiphy_wire wire;

	/* Tablet CamX uses 24 bytes; generic E404 adds an 8-byte extension. */
	if (len != offsetof(struct cam_pipa_csiphy_wire, mipi_flags) && len < sizeof(wire))
		return -EINVAL;
	memset(&wire, 0, sizeof(wire));
	memcpy(&wire, data, len < sizeof(wire) ? len : sizeof(wire));
	if (wire.csiphy_3phase > 1 || wire.secure_mode > 1 ||
		wire.lane_cnt == 0 ||
		wire.lane_cnt > (wire.csiphy_3phase ? 3 : 4) ||
		(wire.mipi_flags & 0xffff0000U))
		return -EINVAL;
	/* Pipa's two cameras use separate PHYs. Mixed/combo mode is unported. */
	if (wire.combo_mode)
		return -EOPNOTSUPP;
	memset(info, 0, sizeof(*info));
	info->lane_assign = wire.lane_assign;
	info->lane_cnt = wire.lane_cnt;
	info->secure_mode = wire.secure_mode;
	info->settle_time = wire.settle_time;
	info->data_rate = wire.data_rate;
	info->mipi_flags = wire.mipi_flags;
	*phase = wire.csiphy_3phase;
	return 0;
}

#endif
