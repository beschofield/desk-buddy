#pragma once
#include <cstdint>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
typedef int esp_err_t; enum { ESP_OK, ESP_ERR_NO_MEM=0x101, ESP_ERR_NVS_NO_FREE_PAGES=0x110d, ESP_ERR_NVS_NEW_VERSION_FOUND=0x1110 };
#define ESP_ERROR_CHECK(x) do{ int e_=(x); if(e_){printf("FATAL %s = %d\n",#x,e_);exit(1);} }while(0)
inline const char* esp_err_to_name(int){return "err";}
enum gpio_num_t:int{GPIO_NUM_1=1,GPIO_NUM_2=2,GPIO_NUM_14=14,GPIO_NUM_15=15,GPIO_NUM_18=18,GPIO_NUM_19=19,GPIO_NUM_20=20,GPIO_NUM_22=22,GPIO_NUM_23=23};
enum gpio_mode_t{GPIO_MODE_DISABLE,GPIO_MODE_OUTPUT}; struct gpio_config_t{uint64_t pin_bit_mask;gpio_mode_t mode;};
int gpio_config(const gpio_config_t*); int gpio_set_level(gpio_num_t,uint32_t);
enum ledc_mode_t{LEDC_LOW_SPEED_MODE}; enum ledc_timer_t{LEDC_TIMER_0}; enum ledc_timer_bit_t{LEDC_T0,LEDC_TIMER_10_BIT=10}; enum ledc_clk_cfg_t{LEDC_AUTO_CLK}; enum ledc_channel_t{LEDC_CHANNEL_0};
struct ledc_timer_config_t{ledc_mode_t speed_mode;ledc_timer_bit_t duty_resolution;ledc_timer_t timer_num;uint32_t freq_hz;ledc_clk_cfg_t clk_cfg;};
struct ledc_channel_config_t{int gpio_num;ledc_mode_t speed_mode;ledc_channel_t channel;ledc_timer_t timer_sel;uint32_t duty;int hpoint;};
inline int ledc_timer_config(const ledc_timer_config_t*){return 0;} inline int ledc_channel_config(const ledc_channel_config_t*){return 0;}
int ledc_set_duty(ledc_mode_t,ledc_channel_t,uint32_t); inline int ledc_update_duty(ledc_mode_t,ledc_channel_t){return 0;}
#define MALLOC_CAP_DMA 8
#define MALLOC_CAP_INTERNAL 2048
inline void* heap_caps_calloc(size_t n,size_t s,uint32_t){return calloc(n,s);} inline size_t heap_caps_get_free_size(uint32_t){return 250000;}
enum spi_host_device_t{SPI2_HOST=1}; enum{SPI_DMA_CH_AUTO=3};
struct spi_bus_config_t{int mosi_io_num,miso_io_num,sclk_io_num,quadwp_io_num,quadhd_io_num,max_transfer_sz;};
int spi_bus_initialize(spi_host_device_t,const spi_bus_config_t*,int);
typedef void* esp_lcd_panel_io_handle_t; typedef int esp_lcd_spi_bus_handle_t;
struct esp_lcd_panel_io_spi_config_t{int cs_gpio_num,dc_gpio_num,spi_mode;unsigned pclk_hz;size_t trans_queue_depth;int lcd_cmd_bits,lcd_param_bits;};
int esp_lcd_new_panel_io_spi(esp_lcd_spi_bus_handle_t,const esp_lcd_panel_io_spi_config_t*,esp_lcd_panel_io_handle_t*);
int esp_lcd_panel_io_tx_param(esp_lcd_panel_io_handle_t,int,const void*,size_t); int esp_lcd_panel_io_tx_color(esp_lcd_panel_io_handle_t,int,const void*,size_t);
void logLine(const char*); extern bool quiet;
#define LOG_(p,t,f,...) do{char b_[256];snprintf(b_,256,f,##__VA_ARGS__);logLine(b_);}while(0)
#define ESP_LOGI(t,f,...) LOG_("I",t,f,##__VA_ARGS__)
#define ESP_LOGW(t,f,...) LOG_("W",t,f,##__VA_ARGS__)
enum esp_log_level_t{ESP_LOG_NONE}; inline void esp_log_level_set(const char*,esp_log_level_t){}
uint32_t esp_random(); int64_t esp_timer_get_time();
typedef uint32_t TickType_t; typedef int BaseType_t; typedef unsigned UBaseType_t; typedef void* TaskHandle_t; typedef void(*TaskFunction_t)(void*);
#define pdPASS 1
#define pdMS_TO_TICKS(x) ((TickType_t)(x))
void vTaskDelay(TickType_t); BaseType_t xTaskCreate(TaskFunction_t,const char*,uint32_t,void*,UBaseType_t,TaskHandle_t*);
struct portMUX_TYPE{int a;}; 
#define portMUX_INITIALIZER_UNLOCKED {0}
#define taskENTER_CRITICAL(m) ((void)(m))
#define taskEXIT_CRITICAL(m) ((void)(m))
typedef struct FB* i2c_master_bus_handle_t; typedef struct FD{int addr;}* i2c_master_dev_handle_t; typedef int i2c_port_num_t;
enum{I2C_NUM_0}; enum i2c_clock_source_t{I2C_CLK_SRC_DEFAULT}; enum i2c_addr_bit_len_t{I2C_ADDR_BIT_LEN_7};
struct i2c_master_bus_config_t{i2c_port_num_t i2c_port;gpio_num_t sda_io_num,scl_io_num;i2c_clock_source_t clk_source;uint8_t glitch_ignore_cnt;struct{uint32_t enable_internal_pullup:1;}flags;};
struct i2c_device_config_t{i2c_addr_bit_len_t dev_addr_length;uint16_t device_address;uint32_t scl_speed_hz;};
inline int i2c_new_master_bus(const i2c_master_bus_config_t*,i2c_master_bus_handle_t*){return 0;}
inline int i2c_master_bus_add_device(i2c_master_bus_handle_t,const i2c_device_config_t*c,i2c_master_dev_handle_t*d){*d=new FD{c->device_address};return 0;}
int i2c_master_probe(i2c_master_bus_handle_t,uint16_t,int);
int i2c_master_transmit(i2c_master_dev_handle_t,const uint8_t*,size_t,int); int i2c_master_receive(i2c_master_dev_handle_t,uint8_t*,size_t,int);
int i2c_master_transmit_receive(i2c_master_dev_handle_t,const uint8_t*,size_t,uint8_t*,size_t,int);
typedef int nvs_handle_t; enum{NVS_READWRITE}; inline int nvs_flash_init(){return 0;} inline int nvs_flash_erase(){return 0;} inline int nvs_open(const char*,int,nvs_handle_t*h){*h=1;return 0;}
int nvs_get_blob(nvs_handle_t,const char*,void*,size_t*); int nvs_set_blob(nvs_handle_t,const char*,const void*,size_t); inline int nvs_commit(nvs_handle_t){return 0;}
