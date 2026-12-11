// placa.h — escolhe qual "tela" o programa vai usar.
//
// O mesmo código roda em dois lugares:
//   - na placa de verdade (Sunton ESP32-8048S043C, tela 800x480);
//   - no simulador do computador (uma janela de 800x480; o mouse faz o papel do dedo).
// Quem decide é o símbolo LGFX_SDL, que só o simulador define.
#pragma once

#if defined(LGFX_SDL)
  // ---------- simulador no PC ----------
  #include <LGFX_AUTODETECT.hpp>
  static LGFX lcd(800, 480);      // janela do mesmo tamanho da tela da placa
#else
  // ---------- placa de verdade ----------
  // A LovyanGFX já traz a configuração desta placa (pinos da tela, do touch e do brilho).
  #include <lgfx_user/LGFX_ESP32S3_RGB_ESP32-8048S043.h>

  // Ajustes do touch (chip GT911) para a placa que temos, testados nela:
  //  - endereço I2C 0x5D (a configuração pronta procura primeiro em 0x14);
  //  - sem pino de interrupção: o aviso de toque não chega ao GPIO18 nesta placa,
  //    e a biblioteca só lia o touch quando esse pino avisava; então lemos sempre;
  //  - o GT911 desta placa conta posições em 480x272 (e não 800x480), então
  //    informamos essa faixa e a biblioteca estica para a tela inteira.
  // setTouch() é chamado de novo porque é nele que a escala é recalculada.
  class LGFX_Placa : public LGFX {
  public:
    LGFX_Placa() {
      auto cfg = _touch_instance.config();
      cfg.i2c_addr = 0x5D;
      cfg.pin_int  = -1;
      cfg.x_min = 0;  cfg.x_max = 479;
      cfg.y_min = 0;  cfg.y_max = 271;
      _touch_instance.config(cfg);
      _panel_instance.setTouch(&_touch_instance);
    }
  };
  static LGFX_Placa lcd;
#endif
