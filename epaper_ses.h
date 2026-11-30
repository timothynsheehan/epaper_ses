#pragma once

#include "esphome/core/component.h"
#include "esphome/components/spi/spi.h"
#include "esphome/core/hal.h" // for GPIO pins

namespace esphome {
namespace epaper_ses {

class EpaperSes : 
//public EPaperBase,
  public Component, 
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
      READY,
      SEND_BLACK,
      WAIT_BLACK,
      SEND_RED,
      WAIT_RED,
      DONE,
      FAILED,
    };

    static constexpr size_t IMAGE_BYTES = (152*296)/8;
    
    void setup() override;
    void dump_config() override;
    void loop() override;
    void set_dc_pin(GPIOPin *dc_pin)  {this->dc_pin_ = dc_pin;}
    void set_busy_pin(GPIOPin *busy_pin) {this->busy_pin_ = busy_pin;}
    void set_reset_pin(GPIOPin *reset_pin) {this->reset_pin_ = reset_pin;}
    void request_update();
    
  protected:
    SesState state_{SesState::OFF};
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

};

}  // namespace epaper_ses
}  // namespace esphome