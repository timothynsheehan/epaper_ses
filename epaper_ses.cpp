#include "epaper_ses.h"
#include "esphome/core/log.h"
#include <cstring>

namespace esphome {
namespace epaper_ses {

static const char *TAG = "epaper_ses.component";


void EpaperSes::setup() {
  // Initialise SPI and other pins
  this->spi_setup();
  this->dc_pin_->setup();
  this->busy_pin_->setup();
  this->reset_pin_->setup();
  this->reset_pin_->digital_write(true);

  memset(this->black_buf_, 0xFF, IMAGE_BYTES);
  memset(this->red_buf_, 0xFF, IMAGE_BYTES);

  // initial draw
  this->state_ = SesState::RESET;

}

void EpaperSes::request_update() {
  this->state_ = SesState::RESET;
  this->enable_loop();
}

void EpaperSes::loop() {
  switch (this->state_) {
    case SesState::OFF:
      this->disable_loop();
      break;
    case SesState::RESET:
      this->reset();
      this->state_ = SesState::INIT_1;
      break;
    case SesState::INIT_1:
      this->command(0x06); // BOOSTER_SOFT_START
      this->data(0x17);
      this->data(0x17);
      this->data(0x17);
      this->command(0x04); // POWER_ON
      this->state_ = SesState::INIT_2;
      break;
    case SesState::INIT_2:
      if (this->isBusy()) break;
      this->command(0x00); // PANEL_SETTING
      this->data(0xCF);

      this->command(0x50); // VCOM_AND_DATA_INTERVAL_SETTING
      this->data(0x77);

      this->command(0x61); // RESOLUTION_SETTING
      //data(EPD_2IN66BSES_WIDTH); // width: 152
      this->data(0x98);
      //data(EPD_2IN66BSES_HEIGHT >> 8); // height: 292
      this->data(0x01);
      //data(EPD_2IN66BSES_HEIGHT & 0xFF);
      this->data(0x28);

      this->command(0x82);
      this->data(0x0A);
      this->state_=SesState::SEND_BUFFERS;
      break;
    case SesState::SEND_BUFFERS:
      this->command(0x10); // black layer
      this->bulkdata(black_buf_,IMAGE_BYTES);
      this->command(0x92);

      this->command(0x13); // red layer
      this->bulkdata(red_buf_,IMAGE_BYTES);
      this->command(0x92); 
      this->command(0x12); // draw
      
      this->state_=SesState::DRAWING;
      break;
    case SesState::DRAWING: 
      if (this->isBusy()) break;
      // initiate sleep
      this->command(0x02);
      this->state_=SesState::DONE;
      break;
    case SesState::DONE:
      if (this->isBusy()) break;
      this->state_=SesState::OFF;
      this->command(0x07); // Deep sleep
      this->data(0xa5); // check code
      this->disable_loop();
      break;
    case SesState::FAILED:
      ESP_LOGD(TAG, "REFRESH FAILED");
      this->state_=SesState::RESET;
    default:
      break;
    
  }

}

void EpaperSes::draw_absolute_pixel_internal(int x,int y, Color color) {
    // black red
    // 00 00 = RED, red low overrides black
    // FF 00 = RED 
    // 00 FF = BLACK, black low + red high off
    // FF FF = white, both black and red active low off
    int arrIndex = (x + (y*get_width_internal()))/8;
    if (arrIndex > IMAGE_BYTES) {
      ESP_LOGD(TAG, "draw pixel passed out of range index %d,%d", x,y);
    }
    uint8_t mask = 0x80 >> (x%8);
    
    if (color.r > color.g && color.r>color.b) {
      // red
      black_buf_[arrIndex] |= mask; // black high = white
      red_buf_[arrIndex] &= ~mask; // red low = red
    }
    else if (color.g > 128 or color.b>128) {
      // white
      black_buf_[arrIndex] |= mask; // both high = white
      red_buf_[arrIndex] |= mask; 
    } else {
      // black
      black_buf_[arrIndex] &= ~mask; // black low for black
      red_buf_[arrIndex] |= mask; // red high for white
    }   
}

void EpaperSes::update() {
  if (this->state_ != SesState::OFF) return; //still refreshing
  this->do_update_();
  this->request_update();
}

void EpaperSes::dump_config() {
  ESP_LOGCONFIG(TAG, "Epaper Ses");
  LOG_PIN(" DC Pin: ", this->dc_pin_);
  LOG_PIN(" BUSY Pin: ", this->busy_pin_);
  LOG_PIN(" RESET Pin: ", this->reset_pin_);
}

void EpaperSes::command(uint8_t cmd) {
  this->dc_pin_->digital_write(false);
  this->enable();
  this->write_byte(cmd);
  this->disable();
}

void EpaperSes::data(uint8_t value) {
  this->dc_pin_->digital_write(true);
  this->enable();
  this->write_byte(value);
  this->disable();
}

void EpaperSes::bulkdata(uint8_t *value,size_t length) {
  this->dc_pin_->digital_write(true);
  this->enable();
  this->write_array(value,length);
  this->disable();
}

void EpaperSes::reset() {
  this->reset_pin_->digital_write(false);
  delay(10);
  this->reset_pin_->digital_write(true);
  delay(100);
}

bool EpaperSes::isBusy() {
  //ESP_LOGD(TAG, "BUSY pin = %d", this->busy_pin_->digital_read());
  //active LOW => BUSY
  return this->busy_pin_->digital_read() == 0;  
}


} // namespace epaper_ses
} // namespace esphome
