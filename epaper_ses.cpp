#include "epaper_ses.h"
#include "esphome/core/log.h"
#include <cstring>

namespace esphome {
namespace epaper_ses {

static const char *TAG = "epaper_ses.component";
static uint8_t redPattern =0xF0;
static uint8_t blackPattern =0x78;


void EpaperSes::setup() {
  // Initialise SPI and other pins
  this->spi_setup();
  this->dc_pin_->setup();
  this->busy_pin_->setup();
  this->reset_pin_->setup();
  this->reset_pin_->digital_write(true);

  memset(this->black_buf_, 0xFF, IMAGE_BYTES);
  memset(this->red_buf_, 0xFF, IMAGE_BYTES);

  this->state_ = SesState::OFF;
  this->disable_loop();

  
  //this->initialise(false);

  //this->testimage();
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
      this->state_=SesState::READY;
      break;
    case SesState::READY:
      // eventually this will do nothing except idle until other 
      // methods request a draw,for now, draw a test image
      this->command(0x13); // red layer
      redPattern = (redPattern << 1) | (redPattern >> 7);
      ESP_LOGD(TAG, "Start Drawing Red %d",redPattern);
      
      memset(this->red_buf_, redPattern, IMAGE_BYTES);
      // draw buffer
      this->command(0x92);
      //this->command(0x12);
      this->state_=SesState::WAIT_RED;
    
      break;
    case SesState::WAIT_RED: 
      if (this->isBusy()) break;
      this->command(0x10); // black layer
      blackPattern = (blackPattern << 2) | (blackPattern >> 6);
      ESP_LOGD(TAG, "Start Drawing Black %d", blackPattern);
      memset(this->black_buf_, blackPattern, IMAGE_BYTES);
      this->bulkdata(black_buf_,IMAGE_BYTES);

      // draw buffer
      this->command(0x92);
      this->command(0x12);
      this->state_=SesState::WAIT_BLACK;

      break;
    case SesState::WAIT_BLACK: 
      if (this->isBusy()) break;
      this->state_=SesState::DONE;
      // initiate sleep
      this->command(0x02);
      //this->disable_loop();
      break;
    case SesState::DONE:
      if (this->isBusy()) break;
      this->state_=SesState::OFF;
      this->command(0x07); // Deep sleep
      this->data(0xa5); // check code
      break;
    default:
      break;
    
  }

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
