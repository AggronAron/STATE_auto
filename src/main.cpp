#include <Arduino.h>
#include <rocciboard.h>     // Include the RocciBoard Library
#include <Servo.h>
#include <Adafruit_LiquidCrystal.h>

RocciBoard rb;
Adafruit_LiquidCrystal lcd(6);

RBColor color_ground(3);
RBLaser laser_recht(1, TYPE_SHORTRANGE);
RBLaser laser_link(0, TYPE_SHORTRANGE);
RBLaser laser_front(5, TYPE_SHORTRANGE);
RBLaser laser_back(4, TYPE_SHORTRANGE);
RBCompass compass(7);

int red = 0;
int green = 0;
int blue = 0; 
int clear = 0; 
int temp = 0; 
int lux = 0;
int farbe = 0;

int distance_link = 0; 
int distance_recht = 0;
int distance_front = 0;
int distance_back = 0;
bool wand_vorne = false;
bool wand_recht = true;
bool wand_links = true;
int fronttile_distance = 0;
int backtile_distance = 0;
int front_wand = 85;
int front_distance = 0;

int DelayCurrent = 0;
int speed = 150;
int sollwert = 0;
int LED = 13;

Servo servoM;

#define PRINTMACRO(X) Serial.println(X);Serial.flush();

enum RobotState 
{
  INIT_FAHRMITTE,
  RUN_FAHRMITTE,
  INIT_DREHEN,
  LINK_DREHEN,
  RECHT_DREHEN,
  TURNAWOUND,
  RUN_DREHEN,
  Opfer,
  Schwarz
};


void drove(double speed = 150)
{
  rb.motor[0].rotate(speed);
  rb.motor[1].rotate(-speed);
}

void stoop()
{
  rb.motor[0].stop(true);
  rb.motor[1].stop(true); 
}

void Blinken(int Takt = 500)
{
  digitalWrite(LED, HIGH);                      
  delay(Takt);
  digitalWrite(LED, LOW);
  delay(Takt);
}

void dispender()
{
  servoM.write(0); 
  delay(500);
  servoM.write(90);
  delay(500);  
}

void farben()
{
  if (color_ground.getClear() > 30
  && color_ground.getRed() < color_ground.getGreen()
  && compass.getPitch() > -10)
  {
    farbe = 0; //weiss
  }

  if (color_ground.getClear() > 15
  && color_ground.getRed() <= color_ground.getGreen()
  && compass.getPitch() > -10)
  {
    farbe = 1; //grau/silber
  }

  if (color_ground.getRed() > color_ground.getGreen()
  && color_ground.getClear() < 15
  && compass.getPitch() > -5)
  {
    farbe = 2; //rot
  }

  if (color_ground.getClear() < 5
  && color_ground.getRed() <= color_ground.getGreen()
  && color_ground.getRed() < 3
  && compass.getPitch() > -5)
  {
    farbe = 3; //schwarz
  }
}

void distance()
{
  distance_link = laser_link.getDistanceMillimeters();
  distance_recht = laser_recht.getDistanceMillimeters();
  distance_front = laser_front.getDistanceMillimeters();
  distance_back = laser_back.getDistanceMillimeters();
}

void walls()
{
  if (distance_front <= front_wand && (farbe == 0 || farbe == 1))     
  {
    wand_vorne = true;
  }
  else
  {
    wand_vorne = false;
  }

  if (distance_recht <= 150 && (farbe == 0 || farbe == 1))
  {
    wand_recht = true;
  }
  else
  {
    wand_recht = false;
  }

  if (distance_link <= 150 && (farbe == 0 || farbe == 1))
  {
    wand_links = true;
  }
  else
  {
    wand_links = false;
  }
}

RobotState currentState = INIT_FAHRMITTE;

void setup()
{
  rb.init();
  rb.initRBSensor(color_ground);
  rb.initRBSensor(laser_recht);
  rb.initRBSensor(laser_link);
  rb.initRBSensor(laser_front);
  rb.initRBSensor(laser_back);
  rb.initRBSensor(compass);
  Serial.begin(9600);
  Serial.println("Robot gestartet");
} 

RobotState state_init_fahrmitte()
{
  int front_tiles = (laser_front.getDistanceMillimeters() + 50) / 300;
  fronttile_distance = (front_tiles - 1) * 300 + front_wand;

  int back_tiles = (laser_back.getDistanceMillimeters() + 50) / 300;
  if(back_tiles < 1)
  {
    back_tiles = 0;
  }
  backtile_distance = (back_tiles + 1) * 300 + 100;
  return RUN_FAHRMITTE;
}

RobotState state_run_fahrmitte()
{
  distance();
  if(laser_front.getDistanceMillimeters() > fronttile_distance && (farbe == 0 || farbe == 1))      //evtl nochmal && color_ground.getClear() > 25                        generellen Clearwert bei Weiß und Silber durch getCLear teilen -> wenn 1 weiß/silber wenn > 1 dann nicht weiß anstatt oder Klammer)
  {
  }
  else          //Abbruch
  {
    if (farbe == 0) //weiss
    {
      return INIT_DREHEN;
    }
    else if (farbe == 1)  //grau/silber
    {
      return INIT_DREHEN;
    }
    else if (farbe == 2) //rot
    {
      return Opfer;
    }
    else if (farbe == 3) //schwarz
    {
      return Schwarz;
    }
  }
  
  if (laser_front.getDistanceMillimeters() <= front_wand)       //Abbruch
  {
    stoop();
    if (farbe == 0) //weiss
    {
      return INIT_DREHEN;
    }
    else if (farbe == 1) //grau/silber
    {
      return INIT_DREHEN;
    }
    else if (farbe == 2) //rot
    {
      return Opfer;
    }
    else if (farbe == 3) //schwarz
    {
      return Schwarz;
    }
  }
  
   else    //Speed
  {
    double speed = 175 + compass.getPitch() * (-3);
    if (speed > 254) 
    {
      speed = 254;
    }
      drove(speed);
  }
    
  return RUN_FAHRMITTE;
}

RobotState state_init_drehen()
{
  if (wand_recht == false)
  {
    return RECHT_DREHEN; 
  }

  if (wand_links == false && wand_recht == true && wand_vorne == true)
  {
    return LINK_DREHEN;
  }

  if (wand_links == true && wand_recht == true && wand_vorne == true)
  {
    return TURNAWOUND;
  }

  else
  {
    return INIT_DREHEN;
  }
}

RobotState state_link_drehen()
{
  DelayCurrent = millis();

    sollwert = sollwert + 270;

  if (sollwert > 360)
  {
    sollwert = sollwert - 360;
  }

  return RUN_DREHEN;
}

RobotState state_recht_drehen()
{
  DelayCurrent = millis();

    sollwert = sollwert + 90;

  if (sollwert > 360)
  {
    sollwert = sollwert - 360;
  }

  return RUN_DREHEN;
}

RobotState state_turnawound()
{
  DelayCurrent = millis();

    sollwert = sollwert + 180;

  if (sollwert > 360)
  {
    sollwert = sollwert - 360;
  }

  return RUN_DREHEN;
}

RobotState state_run_drehen()
{
    int compass180 = compass.getHeading() - sollwert + 360;
    if (compass180 > 360)
    {
      compass180 = compass180 - 360;
    }
    if (compass180 > 180)
    {
      rb.motor[0].rotate(100);              //rechtsdrehung
      rb.motor[1].rotate(100);
    }
    else
    {
  	  rb.motor[0].rotate(-100);             //linksdrehung
      rb.motor[1].rotate(-100);
    }
    if (compass180 > 355 || compass180 < 5)
    {
      stoop();
      return INIT_FAHRMITTE;
    }
    if (DelayCurrent + 5000 < millis())
    {
      drove(-speed);
    }

  return LINK_DREHEN;           //Falsch 
}

RobotState opfer()
{
  drove();
  delay(1000);

  stoop();
    
  for(int i=0;i<6;i++)
  {
    Blinken();                //Opfer
  }

  drove();
  delay(950);
  stoop();
  delay(100);

  dispender();
  
  return INIT_FAHRMITTE;
}

RobotState schwarz()
{
  Blinken();                //Schwarz an

  stoop();

  rb.motor[0].rotate(-150);
  rb.motor[1].rotate(150);
  delay(1250);

  stoop();
  delay(500);
  
  Blinken();

  return LINK_DREHEN;
}

void loop()
{
  farben();
  distance(); 
  walls();
  PRINTMACRO(currentState);

  switch(currentState) 
  {

    case INIT_FAHRMITTE:
    currentState = state_init_fahrmitte();
    break;
        
    case RUN_FAHRMITTE:
    currentState = state_run_fahrmitte();
    break;

    case INIT_DREHEN:
    currentState = state_init_drehen(); 
    break;
        
    case RUN_DREHEN:
    currentState = state_run_drehen();
    break;
              
    case LINK_DREHEN:
    currentState = state_link_drehen();
    break;

    case RECHT_DREHEN:
    currentState = state_recht_drehen(); 
    break;

    case TURNAWOUND:
    currentState = state_turnawound();  
    break;

    case Opfer:
    currentState = opfer();
    break;

    case Schwarz:
    currentState = schwarz();
    break;
  }
}
  