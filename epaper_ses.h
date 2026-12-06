#pragma once

#include "esphome/core/component.h"
#include "esphome/components/spi/spi.h"
#include "esphome/core/hal.h" // for GPIO pins
#include "esphome/components/display/display_buffer.h"
#define SES_WIDTH 152
#define SES_HEIGHT 296

namespace esphome {
namespace epaper_ses {

class EpaperSes : 
  public display::DisplayBuffer,
  public spi::SPIDevice<spi::BIT_ORDER_MSB_FIRST, spi::CLOCK_POLARITY_HIGH, 
                                          spi::CLOCK_PHASE_TRAILING, spi::DATA_RATE_8MHZ>
{
    
  public:
    enum class SesState : uint8_t {
      OFF,
      RESET,
      INIT_1,
      WAIT_POWER,
      INIT_2,
      SEND_BUFFERS,
      DRAWING,
      DONE,
      FAILED
    };

    static constexpr size_t IMAGE_BYTES = (SES_WIDTH*SES_HEIGHT)/8;
    display::DisplayType get_display_type() override { return display::DisplayType::DISPLAY_TYPE_COLOR; }

    
    void setup() override;

    void update() override;
    void dump_config() override;
    void loop() override;
    void set_dc_pin(GPIOPin *dc_pin)  {this->dc_pin_ = dc_pin;}
    void set_busy_pin(GPIOPin *busy_pin) {this->busy_pin_ = busy_pin;}
    void set_reset_pin(GPIOPin *reset_pin) {this->reset_pin_ = reset_pin;}
    void request_update();
    
  protected:
    SesState state_{SesState::OFF};
    int get_width_internal() override { return SES_WIDTH; }
    int get_height_internal() override { return SES_HEIGHT; }
    void command(uint8_t cmd); 
    void data(uint8_t value); 
    void bulkdata(uint8_t *value,size_t length);
    void reset();
    bool isBusy();
    
    GPIOPin *dc_pin_ = nullptr;
    GPIOPin *reset_pin_ = nullptr;
    GPIOPin *busy_pin_ = nullptr;

    static const uint8_t INIT_SEQ[];
    static const size_t INIT_SEQ_LEN;
    uint8_t black_buf_[IMAGE_BYTES];
    uint8_t red_buf_[IMAGE_BYTES];

    void draw_absolute_pixel_internal(int x, int y, Color color) override;
    
};

}  // namespace epaper_ses
}  // namespace esphome