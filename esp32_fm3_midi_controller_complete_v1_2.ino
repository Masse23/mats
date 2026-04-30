//
//esp32_fm3_midi_controller_complete_v.1.1  - first release of complete code. pins 26 and 27 switched due to better wiring.
//esp32_fm3_midi_controller_complete_v.1.2  - buttons switched due to better wiring, button 1-4 control effects, 5-8 scenes. also displays are mapped 1-4 effects and 5-8 scenes
//
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>
#include <Fonts/FreeSansBold24pt7b.h>
#include <AxeFxControl.h>

// ---------------- MIDI ----------------
HardwareSerial MidiSer(2);
#define MIDI_RX 16
#define MIDI_TX 17

// ---------------- I2C ----------------
#define MUX_ADDR 0x70
#define OLED_ADDR 0x3C

#define NUM_SCENES 4
#define NUM_EFFECT_DISPLAYS 4
#define CONTRAST_ON 255
#define CONTRAST_DIM 2

Adafruit_SH1106G display(128, 64, &Wire);
AxeSystem Axe(0x11);  // FM3

// ---------------- Scene storage ----------------
char sceneNames[NUM_SCENES][6];  // 5 letters + null
uint8_t activeScene = 0;

// ---------------- Effect storage ----------------
char effectNames[NUM_EFFECT_DISPLAYS][6];
bool effectActive[NUM_EFFECT_DISPLAYS];
AxeEffect effectObjects[NUM_EFFECT_DISPLAYS];  // store AxeEffect objects for toggling

// ---------------- Priority Effects ----------------
const char* PRIORITY_EFFECTS[] = {"DRV1","DLY1","GEQ1","PLX1","TRM1"};
const uint8_t NUM_PRIORITY = sizeof(PRIORITY_EFFECTS)/sizeof(PRIORITY_EFFECTS[0]);

// ---------------- Custom Display Names ----------------
const char* getDisplayName(const char* tag) {
  if (strncmp(tag,"DRV1",4)==0) return "Drive";
  if (strncmp(tag,"DLY1",4)==0) return "Delay";
  if (strncmp(tag,"GEQ1",4)==0) return "+3dB";
  if (strncmp(tag,"PLX1",4)==0) return "Plxvb";
  if (strncmp(tag,"TRM1",4)==0) return "Trem";
  return tag;
}

// ---------------- I2C Mux ----------------
void tcaSelect(uint8_t channel) {
  Wire.beginTransmission(MUX_ADDR);
  Wire.write(1 << channel);
  Wire.endTransmission();
}

// ---------------- Draw Scene ----------------
void drawScene(uint8_t index){

  // Scenes now on displays 5–8
  tcaSelect(NUM_EFFECT_DISPLAYS + index);

  display.clearDisplay();
  display.setFont(&FreeSansBold24pt7b);
  display.setTextColor(SH110X_WHITE);

  char displayName[6];
  strncpy(displayName,sceneNames[index],5);
  displayName[5]='\0';

  int16_t x1,y1; uint16_t w,h;
  display.getTextBounds(displayName,0,0,&x1,&y1,&w,&h);
  if(w>display.width()){
    displayName[4]='\0';
    display.getTextBounds(displayName,0,0,&x1,&y1,&w,&h);
  }

  int16_t x=(display.width()-w)/2 - x1;
  int16_t y=46;

  display.setCursor(x,y);
  display.print(displayName);

  if(index==activeScene){
    display.setContrast(CONTRAST_ON);
    display.fillRect(x, display.height()-2-5+2, w, 4, SH110X_WHITE);
  } else {
    display.setContrast(CONTRAST_DIM);
  }

  display.display();
}
// ---------------- Draw Effect ----------------
// ---------------- Draw Effect ----------------
void drawEffect(uint8_t slot){

  // Effects now on displays 1–4
  tcaSelect(slot);

  display.clearDisplay();
  display.setFont(&FreeSansBold24pt7b);

  const char* nameToDisplay = getDisplayName(effectNames[slot]);

  int16_t x1,y1; uint16_t w,h;
  display.getTextBounds(nameToDisplay,0,0,&x1,&y1,&w,&h);

  if(w>display.width()){
    static char truncated[6];
    strncpy(truncated,nameToDisplay,4);
    truncated[4]='\0';
    nameToDisplay=truncated;
    display.getTextBounds(nameToDisplay,0,0,&x1,&y1,&w,&h);
  }

  int16_t x=(display.width()-w)/2 - x1;
  int16_t y=46;

  display.setCursor(x,y);
  display.setTextColor(SH110X_WHITE);
  display.print(nameToDisplay);

  if(effectActive[slot]){
    display.setContrast(CONTRAST_ON);
    display.fillRect(x, display.height()-2-5+2, w, 4, SH110X_WHITE);
  } else {
    display.setContrast(CONTRAST_DIM);
  }

  display.display();
}
// ---------------- Button 74HC165 ----------------
#define PIN_LOAD   18
#define PIN_CE     27
#define PIN_CLOCK  19
#define PIN_DATA   26
uint8_t lastButtons = 0;

uint8_t readButtons165(){
  uint8_t val=0;
  digitalWrite(PIN_LOAD,LOW); delayMicroseconds(5); digitalWrite(PIN_LOAD,HIGH);
  digitalWrite(PIN_CE,LOW);
  for(int i=0;i<8;i++){
    val<<=1; val|=digitalRead(PIN_DATA);
    digitalWrite(PIN_CLOCK,LOW); delayMicroseconds(1); digitalWrite(PIN_CLOCK,HIGH); delayMicroseconds(1);
  }
  digitalWrite(PIN_CE,HIGH);
  return val;
}

// ---------------- Toggle Effect ----------------
void toggleEffectSlot(uint8_t slot){
  if(slot >= NUM_EFFECT_DISPLAYS) return;

  AxeEffect &effect = effectObjects[slot];
  if(effect.getEffectId()==0) return; // skip if no valid effect stored

  // toggle bypass/enable
  if(effectActive[slot]){
    effect.bypass();     // bypass effect
    effectActive[slot]=false;
  } else {
    effect.enable();     // enable effect
    effectActive[slot]=true;
  }

  // redraw only this effect display
  drawEffect(slot);

  Serial.print("Toggled effect "); Serial.print(getDisplayName(effectNames[slot]));
  Serial.print(". Now Active: "); Serial.println(effectActive[slot]);
}

// ---------------- Setup ----------------
void setup(){
  Serial.begin(115200);
  delay(100);
  Serial.println("ESP32 FM3 Scene + Effects Controller");

  Wire.begin(21,22); Wire.setClock(400000);

  pinMode(PIN_LOAD,OUTPUT); pinMode(PIN_CE,OUTPUT); pinMode(PIN_CLOCK,OUTPUT); pinMode(PIN_DATA,INPUT);
  digitalWrite(PIN_LOAD,HIGH); digitalWrite(PIN_CE,HIGH); digitalWrite(PIN_CLOCK,HIGH);

  // Init scene displays
  for(int i=0;i<NUM_SCENES;i++){
    tcaSelect(i);
    display.begin(OLED_ADDR,true);
    delay(20);
    strncpy(sceneNames[i],"-----",5);
    drawScene(i);
  }

  // Init effect displays
  for(uint8_t i=0;i<NUM_EFFECT_DISPLAYS;i++){
    tcaSelect(NUM_SCENES+i);
    display.begin(OLED_ADDR,true);
    delay(20);
    strncpy(effectNames[i],"-----",5);
    effectActive[i]=false;
    drawEffect(i);
  }

  // MIDI
  MidiSer.begin(31250,SERIAL_8N1,MIDI_RX,MIDI_TX);
  delay(50);
  Axe.begin(MidiSer,1);
  delay(50);

  // Callbacks
  Axe.registerPresetChangeCallback(onPresetChange);
  Axe.registerSceneNameCallback(onSceneName);

  // Request initial data
  for(uint8_t i=0;i<NUM_SCENES;i++) Axe.requestSceneName(i+1);
  Axe.requestPresetDetails();
  Axe.fetchEffects(true);
}

// ---------------- Effect debounce ----------------
unsigned long lastEffectToggle = 0;
const unsigned long EFFECT_DEBOUNCE_MS = 500;

void loop(){
  Axe.update();

  uint8_t raw = readButtons165();
  uint8_t buttons = ~raw;   // active low

  unsigned long now = millis();

  if(buttons != lastButtons){

    // --------------------------------------------------
    // BUTTONS 1–4  → EFFECT TOGGLES  (bits 0–3)
    // --------------------------------------------------
    if(now - lastEffectToggle >= EFFECT_DEBOUNCE_MS){
      for(uint8_t b=0; b<NUM_EFFECT_DISPLAYS; b++){
        if((buttons & (1<<b)) && !(lastButtons & (1<<b))){
          toggleEffectSlot(b);
          lastEffectToggle = now;
          break;  // only one toggle per 500 ms
        }
      }
    }

    // --------------------------------------------------
    // BUTTONS 5–8  → SCENE SELECT  (bits 4–7)
    // --------------------------------------------------
    for(uint8_t i=0; i<NUM_SCENES; i++){
      uint8_t bit = i + 4;

      if((buttons & (1<<bit)) && !(lastButtons & (1<<bit))){
        if(activeScene != i){

          // Turn off underline on old scene
          drawScene(activeScene);

          // Send scene change to FM3
          Axe.sendSceneChange(i+1);

          activeScene = i;

          // Highlight new scene
          drawScene(i);

          // Refresh effect states for new scene
          Axe.requestPresetDetails();
        }
      }
    }

    lastButtons = buttons;
  }
}

// ---------------- Preset Change Callback ----------------
void onPresetChange(AxePreset preset){
  activeScene=preset.getSceneNumber()-1;
  drawScene(activeScene);

  // Update scene names
  for(uint8_t i=0;i<NUM_SCENES;i++) Axe.requestSceneName(i+1);

  // Update active effects
  updateEffectsDisplay(preset);

  // Print active scene and effects to serial
  Serial.print("Active Scene: "); Serial.println(sceneNames[activeScene]);
  printActiveEffects();
}

// ---------------- Scene Name Callback ----------------
void onSceneName(const SceneNumber number,const char* name,const byte length){
  if(number<1 || number>NUM_SCENES || !name) return;
  strncpy(sceneNames[number-1],name,5);
  sceneNames[number-1][5]='\0';
  drawScene(number-1);
}

// ---------------- Update Effects ----------------
void updateEffectsDisplay(AxePreset &preset){
  uint8_t slot=0;

  // Priority effects first
  for(uint8_t p=0;p<NUM_PRIORITY;p++){
    for(EffectIndex i=0;i<preset.getEffectCount();i++){
      AxeEffect effect=preset.getEffectAt(i);
      char tag[6]; effect.copyEffectTag(tag,6);
      if(strncmp(tag,PRIORITY_EFFECTS[p],5)==0){
        strncpy(effectNames[slot],tag,5); effectNames[slot][5]='\0';
        effectActive[slot]=!effect.isBypassed();
        effectObjects[slot] = effect;   // store effect object for toggling
        drawEffect(slot);
        slot++; if(slot>=NUM_EFFECT_DISPLAYS) return;
      }
    }
  }

  // Remaining effects
  for(EffectIndex i=0;i<preset.getEffectCount();i++){
    AxeEffect effect=preset.getEffectAt(i);
    char tag[6]; effect.copyEffectTag(tag,6);
    bool alreadyUsed=false;
    for(uint8_t s=0;s<slot;s++){
      if(strncmp(effectNames[s],tag,5)==0){alreadyUsed=true;break;}
    }
    if(!alreadyUsed){
      strncpy(effectNames[slot],tag,5); effectNames[slot][5]='\0';
      effectActive[slot]=!effect.isBypassed();
      effectObjects[slot] = effect;       // store effect object for toggling
      drawEffect(slot);
      slot++; if(slot>=NUM_EFFECT_DISPLAYS) return;
    }
  }

  while(slot<NUM_EFFECT_DISPLAYS){
    strncpy(effectNames[slot],"-----",5); effectNames[slot][5]='\0';
    effectActive[slot]=false;
    effectObjects[slot] = AxeEffect();   // clear
    drawEffect(slot);
    slot++;
  }
}

// ---------------- Print Active Effects ----------------
void printActiveEffects(){
  Serial.print("Active Effects: ");
  for(uint8_t i=0;i<NUM_EFFECT_DISPLAYS;i++){
    if(effectActive[i]){
      Serial.print(getDisplayName(effectNames[i]));
      Serial.print(" ");
    }
  }
  Serial.println();
}
