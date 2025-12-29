/*
 * Copyright (C) 2015-2022 Banma Network Technology Co.,Ltd.
 */

#ifndef _HWM_CLIENT_H_
#define _HWM_CLIENT_H_

#include <sys/cdefs.h>
#include <stdint.h>

__BEGIN_DECLS;
#define MAX_INPUT_MSG 30
#define MAXSIZE 2048
#define HWM_TOKEN_DISPLAY "virtio-display"
#define HWM_TOKEN_INPUT "virtio-input"
#define HWM_TOKEN_PAGE "virtio-page"
#define MAX_CLIENT_NUMS 64
#define MAX_SCANOUT_COUNT 8

/*page*/
enum hwm_page_command_type {
    HWM_CLIENT_GET_DISPLAY_INFO = 0,
    HWM_CLIENT_IMPORT_BUFFER,
    HWM_CLIENT_RELEASE_BUFFER,
    HWM_CLIENT_SET_BUFFER,
    HWM_CLIENT_FLUSH_BUFFER,
    HWM_CLIENT_ERROR,
};

typedef struct hwm_backend_page_info {
    uint8_t scout_index;
    int display_id;
    int screen_width;
    int screen_height;
} hwm_backend_page_info_t;

struct import_buffer_info {
    uint32_t format;
    uint32_t width;
    uint32_t height;
    uint32_t res_id;
    int fd;
};

struct release_buffer_info {
    uint32_t res_id;
};

struct set_buffer_info {
    uint32_t x;
    uint32_t y;
    uint32_t res_id;
};

struct flush_buffer_info {
    uint32_t format;
    uint32_t width;
    uint32_t height;
    uint32_t x;
    uint32_t y;
    uint32_t res_id;
};

typedef struct hwm_backend_page_command {
    enum hwm_page_command_type command_type;
    uint8_t scout_index;
    union {
        struct import_buffer_info import_buffer;
        struct release_buffer_info release_buffer;
        struct set_buffer_info set_buffer;
        struct flush_buffer_info flush_buffer;
    } flush_data;
} hwm_backend_page_command_t;

/*end*/

/*display info*/
struct scanout_params {
    int x_start, y_start;
    int width, height;
    uint32_t stride_force;
    uint8_t touch_dev_en;
    uint8_t touch_dev_id;
    unsigned char gvm_id;
};

typedef struct hwm_scanout_display_info {
    unsigned int num_scanouts;
    struct scanout_params sparams[MAX_SCANOUT_COUNT];
} hwm_scanout_display_info_t;
/*end*/

enum hwm_msgtype_e {
    HWM_MSGTYPE_NONE = 0,
    /*out*/
    HWM_MSGTYPE_DUMMY,
    HWM_MSGTYPE_CHECK_TOKEN,
    HWM_MSGTYPE_WINDOW_VISIBILITY_REQUEST,
    HWM_MSGTYPE_CLIENT_READY,
    HWM_MSGTYPE_INPUT_DATA_EVENT_PAGE,
    HWM_MSGTYPE_GET_DISPLAY_INFO,
    HWM_MSGTYPE_REGISTER_SCANOUT,
    /*in*/
    HWM_MSGTYPE_INPUT_DATA_EVENT = 100,
    HWM_MSGTYPE_INPUT_DEVICE,
    HWM_MSGTYPE_CREATE_WINDOW,
    HWM_MSGTYPE_DISPLAY_COMMAND,
    HWM_MSGTYPE_MAX,
};

enum hwm_errcode_e {
    HWM_ERRCODE_NO_CLIENT_SPACE = -4,
    HWM_ERRCODE_INVAILD_REQUEST = -3,
    HWM_ERRCODE_INVAILD_TOKEN = -2,
    HWM_ERRCODE_ERR = -1,
    HWM_ERRCODE_OK = 0,
};

struct hwm_hdr {
    enum hwm_msgtype_e msg_type;
    enum hwm_errcode_e resp_code;
    /*Only work with some special client, so we need this checkcode.
	 * If you want to create a client communicate HWM, maybe you need to contact HWM's onwer*/
    char checkcode[32];
    uint16_t data_len;
};

typedef enum {
    HWM_INPUT_EVENT_DOWN,
    HWM_INPUT_EVENT_UP,
    HWM_INPUT_EVENT_MOTION,
    HWM_INPUT_EVENT_CANCEL,
    HWM_INPUT_EVENT_RESERVE1,
    HWM_INPUT_EVENT_RESERVE2,
} hwm_input_event_type_e;

/** Virtio Input data*/
typedef struct {
    unsigned char index;
    unsigned char event_type;
    unsigned short x;
    unsigned short y;
    unsigned char slot_id;
    unsigned char dev_id;
    unsigned int time;
} hwm_input_data_t;

typedef struct hwm_input_frame {
    unsigned char msg_num;
    hwm_input_data_t msg[MAX_INPUT_MSG];
} hwm_input_frame_t;

typedef enum {
    HWM_GVMID_IVI,
    HWM_GVMID_SYS,
    HWM_GVMID_ANDROID = HWM_GVMID_SYS,
} hwm_gvmid_t;

struct hwm_request_window_visibility {
    /* Guest vm id, refer to the hwm_gvm_t*/
    unsigned char gvm_id;
    /* output index in guest vm*/
    unsigned int output_idx;
    /* 0 for invisible, 1 for visible */
    unsigned char visibility;
};

struct hwm_request_check_token {
    char buff[64];
    uint8_t scanout_index;
};

/*
 * Client send request message to HWM
 * */
typedef struct hwm_message_request {
    struct hwm_hdr hdr;

    union {
        struct hwm_input_frame input_frame;
        struct hwm_request_window_visibility window_visibility;
        struct hwm_request_check_token token;
    } data;
} hwm_message_request_t;

/*
 * HWM send message to Client
 * */
typedef struct hwm_message {
    struct hwm_hdr hdr;

    union {
        struct hwm_input_frame input_frame;
        struct hwm_backend_page_info backend_info;
        struct hwm_backend_page_command backend_command;
        struct hwm_scanout_display_info display_info;
    } data;
} hwm_message_t;

/*
 * Send response to HWM/Client
 * */
typedef struct hwm_message_repsonse {
    struct hwm_hdr hdr;
} hwm_message_response_t;

struct hwm_input_listener {
    int (*handle_input_frame)(void *data, struct hwm_input_frame *frame, uint16_t frame_len);
};

typedef struct hwm_client {
    int socket_fd;
    int connected;
    char token[64];
    pthread_t tid;
    pthread_mutex_t lock;
    void *input_priv_data;
    uint16_t type_mask;
    int status;
    struct hwm_backend_page_display_listener *backend_page_listener;
    struct hwm_input_listener *input_listener;
    struct hwm_scanout_display_info display_info;
} hwm_client_t;

struct hwm_client *hwm_client_init(char *token);
void hwm_client_deinit(struct hwm_client *);
void hwm_add_input_listener(struct hwm_client *client, struct hwm_input_listener *cbs, void *data);
int hwm_set_window_visibility(hwm_client_t *client,
                              unsigned char gvm_id,
                              unsigned int output_idx,
                              unsigned char visibility);

/*page*/
struct hwm_backend_page_display_listener {
    int (*handle_page_create_window)(struct hwm_backend_page_info *backend_info, uint16_t msg_len);
    int (*handle_page_display_command)(struct hwm_backend_page_command *backend_command,
                                       uint16_t msg_len);
};
void hwm_add_backend_page_display_listener(struct hwm_client *client,
                                           struct hwm_backend_page_display_listener *cbs);
int hwm_page_backend_send_touch_to_server(struct hwm_client *client, struct hwm_input_frame frame);
int hwm_page_backend_register_scanout(struct hwm_client *client, uint8_t scanout_index);

/*end*/

__END_DECLS

#endif
