#include  <asm/types.h>

// Placeholder for the two symbolic include files - start
#include "mach/da8xx.h"

#define FINAL 1
#define HARDWARE FINAL
#define INPUTS 4

enum
  {
    GP0_0,GP0_1,GP0_2,GP0_3,GP0_4,GP0_5,GP0_6,GP0_7,GP0_8,GP0_9,GP0_10,GP0_11,GP0_12,GP0_13,GP0_14,GP0_15,
    GP1_0,GP1_1,GP1_2,GP1_3,GP1_4,GP1_5,GP1_6,GP1_7,GP1_8,GP1_9,GP1_10,GP1_11,GP1_12,GP1_13,GP1_14,GP1_15,
    GP2_0,GP2_1,GP2_2,GP2_3,GP2_4,GP2_5,GP2_6,GP2_7,GP2_8,GP2_9,GP2_10,GP2_11,GP2_12,GP2_13,GP2_14,GP2_15,
    GP3_0,GP3_1,GP3_2,GP3_3,GP3_4,GP3_5,GP3_6,GP3_7,GP3_8,GP3_9,GP3_10,GP3_11,GP3_12,GP3_13,GP3_14,GP3_15,
    GP4_0,GP4_1,GP4_2,GP4_3,GP4_4,GP4_5,GP4_6,GP4_7,GP4_8,GP4_9,GP4_10,GP4_11,GP4_12,GP4_13,GP4_14,GP4_15,
    GP5_0,GP5_1,GP5_2,GP5_3,GP5_4,GP5_5,GP5_6,GP5_7,GP5_8,GP5_9,GP5_10,GP5_11,GP5_12,GP5_13,GP5_14,GP5_15,
    GP6_0,GP6_1,GP6_2,GP6_3,GP6_4,GP6_5,GP6_6,GP6_7,GP6_8,GP6_9,GP6_10,GP6_11,GP6_12,GP6_13,GP6_14,GP6_15,
    GP7_0,GP7_1,GP7_2,GP7_3,GP7_4,GP7_5,GP7_6,GP7_7,GP7_8,GP7_9,GP7_10,GP7_11,GP7_12,GP7_13,GP7_14,GP7_15,
    GP8_0,GP8_1,GP8_2,GP8_3,GP8_4,GP8_5,GP8_6,GP8_7,GP8_8,GP8_9,GP8_10,GP8_11,GP8_12,GP8_13,GP8_14,GP8_15,
    NO_OF_GPIOS,
    UART0_TXD,UART0_RXD,UART1_TXD,UART1_RXD,
    SPI1_MOSI,SPI1_MISO,SPI1_SCL,SPI1_CS,
    EPWM1A,EPWM1B,APWM0,APWM1,EPWM0B
  };

typedef   struct gpio_controller *__iomem     GPIOC;

typedef struct
{
  int     Pin;      // GPIO pin number
  GPIOC   pGpio;    // GPIO bank base address
  u32     Mask;     // GPIO pin mask
} INPIN;
// Placeholder for the two symbolic include files - stop


#define   __USE_POSIX

#include  <linux/kernel.h>
#include  <linux/init.h>
#include  <linux/ioport.h>
#include  <linux/delay.h>
#include  <asm/gpio.h>
#include  <asm/io.h>
#include  <linux/circ_buf.h>
#include  "d_iic.h"
#include  "d_sound.h"

#include <asm/fiq.h>
#include <mach/irqs.h>
#include <linux/err.h>

void cp_intc_ack_irq(unsigned int irq);
void cp_intc_fiq_enable(bool enable, unsigned int irq);
void cp_intc_set_channel(unsigned int channel, unsigned int irq);
unsigned int cp_intc_get_gpir(void);
unsigned int cp_intc_get_hpir(int val);
u64 read_cycles_none(void);
#define BUFFER_SIZE 256
struct IIC_control_t IicCtrl;
static bool iic_enabled = false;

// Structure used for Fiq interrupt access to sound data and hardware
#define SOUND_SAMPLES 32000
struct SOUND_control_t
{
  u16 Samples[SOUND_SAMPLES];
  u32 ReadPtr;
  u32 WritePtr;
  u16 *eHRPWM0;
  u32 Ticks;
  u32 Freq;
  u32 ZeroVolume;
  bool enabled;
};

struct SOUND_control_t SoundCtrl;
static int fiq_acquired = 0;
static struct IIC_data_package *IicList1[INPUTS+1];
static struct IIC_data_package *IicList2[INPUTS+1];
static struct IIC_data_package *IicNone[1];
static struct IIC_data_package ** volatile ActiveIic = IicList1;
static struct IIC_data_package **CurrentIic = IicList1;
static DEFINE_SPINLOCK(IicLock);

//*****************************************************************************
#if       (HARDWARE == FINAL)
//*****************************************************************************
//*****************************************************************************

/*! \page IicModuleResources Gpios and Resources used for Module
 *
 *  Describes use of gpio and resources\n
 *
 *  \verbatim
 */

INPIN     IicPortPin[][IIC_PORT_PINS] =
  {
    { // Input port 1
      { GP8_11 , NULL, 0 }, // Buffer disable
      { GP0_2  , NULL, 0 }, // Pin 5  - Digital input   // CLOCK
      { GP0_15 , NULL, 0 }, // Pin 6  - Digital output  // DATA
    },
    { // Input port 2
      { GP8_14 , NULL, 0 }, // Buffer disable
      { GP0_14 , NULL, 0 }, // Pin 5  - Digital input   // CLOCK
      { GP0_13 , NULL, 0 }, // Pin 6  - Digital output  // DATA
    },
    { // Input port 3
      { GP7_9  , NULL, 0 }, // Buffer disable
      { GP0_12 , NULL, 0 }, // Pin 5  - Digital input   // CLOCK
      { GP1_14 , NULL, 0 }, // Pin 6  - Digital output  // DATA
    },
    { // Input port 4
      { GP7_10 , NULL, 0 }, // Buffer disable
      { GP1_13 , NULL, 0 }, // Pin 5  - Digital input   // CLOCK
      { GP1_15 , NULL, 0 }, // Pin 6  - Digital output  // DATA
    },
  };

/*  \endverbatim
 *  \n
 */

#else
#error Structs only defined for HARDWARE == FINAL
#endif

#define   CMPB                          0xA
#define   SETSoundLevel(Level)          {\
                                          SoundCtrl.eHRPWM0[CMPB] = Level;  /* The amplitude for this */\
                                                                  /* very and/or following  */\
                                                                  /* samples/periods        */\
                                        }
#define ETCLR 0x1C
#define CLEAREvent() {\
  SoundCtrl.eHRPWM0[ETCLR] = 0x1;\
}

#define ETFLG 0x1B
#define CHECKEvent() (SoundCtrl.eHRPWM0[ETFLG] & 0x1)
   
static void sound_disable(void)
{
  cp_intc_fiq_enable(false, IRQ_DA8XX_EHRPWM0);
  SoundCtrl.enabled = false;
}

static void sound_enable(void)
{
  if (!SoundCtrl.enabled)
  {
    CLEAREvent();
    cp_intc_fiq_enable(true, IRQ_DA8XX_EHRPWM0);
  }
  SoundCtrl.enabled = true;
}

static void sound_fiq_handler(void *data)
{
  if (SoundCtrl.ReadPtr != SoundCtrl.WritePtr)
  {
    SETSoundLevel(SoundCtrl.Samples[SoundCtrl.ReadPtr]);
    SoundCtrl.ReadPtr = (SoundCtrl.ReadPtr + 1) % SOUND_SAMPLES;
  }
  else
  {
    SETSoundLevel(SoundCtrl.ZeroVolume);
    // no need for more ints until we have more data
    sound_disable();
  }
  CLEAREvent();
}


static void iic_disable(void)
{
  cp_intc_fiq_enable(false, IRQ_DA8XX_TINT34_1);
  iic_enabled = false;
}

static void iic_enable(void)
{
  cp_intc_fiq_enable(true, IRQ_DA8XX_TINT34_1);
  if (!iic_enabled)
  {
    iic_enabled = true;
  }
}

static void iic_build_active(void)
{
  struct IIC_data_package **iic;
  struct IIC_data_package **iicPtr;
  int Port;
  spin_lock(&IicLock);
  // build new active list
  if (CurrentIic == IicList1)
    iic = IicList2;
  else
    iic = IicList1;
  iicPtr = iic;
  for (Port=0; Port < INPUTS; Port++)
    if (IicCtrl.data_package[Port].active)
      *iicPtr++ = &IicCtrl.data_package[Port];
  *iicPtr = NULL;
  // make it current list
  CurrentIic = iic;
  if (ActiveIic != IicNone)
    ActiveIic = iic;
  if (iic == iicPtr)
    iic_disable();
  else
    iic_enable();
  spin_unlock(&IicLock);
}

static u8 iic_fiq_handler(struct IIC_data_package *iic)
{
    if (iic->clock_state)
      PINHigh(iic->port,IIC_PORT_CLOCK)
    else
      PINLow(iic->port,IIC_PORT_CLOCK);
    switch (iic->transfer_state) {
      case TRANSFER_START  : // Make sure to SYNC into Timer settings 
	                     // to ensure first bit time having full length 
                             iic->transfer_state = TRANSFER_START2;
                             iic->read_start_send = (iic->write_length && iic->read_length);
	                     break;

      case TRANSFER_START2 : // Generate start condition
                             PINLow(iic->port,IIC_PORT_DATA);
			     PINOutput(iic->port,IIC_PORT_DATA);
                             iic->clock_state = 0;
                             iic->nacked = false;
                             iic->transfer_state = TRANSFER_ADDR;
                             break;
			     
      case TRANSFER_ADDR  :  iic->data_byte = (iic->addr << 1);
                             // Check if write_lenght = 0? In given case we are to do a read
                             if (!iic->write_length)
                               iic->data_byte |= 1;

                             iic->byte = -1;       // Byte is offset one as it's increased by writing address
                             iic->write_length++; // Need to transfer Address as well

      case TRANSFER_DATA :   
                             iic->transfer_state = TRANSFER_WBIT;
                             iic->bit  = 0x80;
			     PINOutput(iic->port,IIC_PORT_DATA);

      case TRANSFER_WBIT:  if (!iic->clock_state) {
                               if (iic->data_byte & iic->bit)
                                 PINHigh(iic->port,IIC_PORT_DATA)
                               else
                                 PINLow(iic->port,IIC_PORT_DATA);
                               iic->bit >>= 1;
                             }
                             else if (!iic->bit)
                             {
                               iic->byte++;
                               iic->write_length--;
                               iic->transfer_state = TRANSFER_RACK;
                             }
                             iic->clock_state ^= 1;
                             break;

      case TRANSFER_READ  :  
                             PINInput(iic->port,IIC_PORT_DATA);
                             iic->transfer_state = TRANSFER_RBIT;
                             iic->bit  = 0x80;
                             iic->data_byte = 0;

      case TRANSFER_RBIT :   if (iic->clock_state) {
                               iic->data_byte |= PINRead(iic->port, IIC_PORT_DATA)? iic->bit:0;
                               iic->bit >>= 1;

                               if (!iic->bit)
                               {
                                 iic->data[iic->byte] = iic->data_byte;
                                 iic->byte++;
                                 iic->read_length--;
                                 iic->transfer_state = TRANSFER_WACK;
                               }
                             }
                             iic->clock_state ^= 1;
                             break;

      case TRANSFER_RACK  :  if (!iic->clock_state)
                               PINInput(iic->port,IIC_PORT_DATA)
                             else {
                               if (PINRead(iic->port, IIC_PORT_DATA) == 0) {
                                 if (iic->write_length) {
                                   iic->data_byte = iic->data[iic->byte];
				   iic->wait_cycles = 4;
                                   iic->transfer_state = TRANSFER_WAIT;
				 }
                                 else if (iic->read_start_send)
                                   iic->transfer_state = TRANSFER_RESTART;
                                 else if (iic->read_length) {
				   iic->wait_cycles = 4;
                                   iic->transfer_state = TRANSFER_WAIT;
				 }
                                 else
                                   iic->transfer_state = TRANSFER_STOP;
                               }
                               else
                               {
                                 iic->nacked = true;
                                 iic->transfer_state = TRANSFER_STOP;
                               }
                             }

                             iic->clock_state ^= 1;
                             break;

      case TRANSFER_WACK  :  if (!iic->clock_state) {
                               if (iic->read_length)
                                 PINLow(iic->port,IIC_PORT_DATA)  // ACK
                               else
                                 PINHigh(iic->port,IIC_PORT_DATA);  // NACK the last one
			       PINOutput(iic->port,IIC_PORT_DATA);
                             } else {
                               if (iic->read_length) {
				 iic->wait_cycles = 2;
				 iic->transfer_state = TRANSFER_WAIT;
			       }
                               else
                                   iic->transfer_state = TRANSFER_STOP;
                             }
                             iic->clock_state ^= 1;
                             break;

      case TRANSFER_WAIT  :  if (iic->wait_cycles--) {}
	                     else if (iic->write_length)
			       iic->transfer_state = TRANSFER_DATA;
                             else if (iic->read_length)
			       iic->transfer_state = TRANSFER_READ;
	                     break;

      case TRANSFER_STOP  :  
                             PINLow(iic->port,IIC_PORT_DATA);
 			     PINOutput(iic->port,IIC_PORT_DATA);

                             if (iic->clock_state)
                               iic->transfer_state = TRANSFER_STOP2;
                             iic->clock_state = 1;
                             break;

      case TRANSFER_STOP2 :  PINHigh(iic->port,IIC_PORT_DATA);
                             iic->transfer_state = TRANSFER_STOP3;
                             break;

      case TRANSFER_STOP4 :  if (iic->wait_cycles-- <= 0)
			       iic->transfer_state = TRANSFER_IDLE;
                             break;

      case TRANSFER_RESTART  :  
                             PINLow(iic->port,IIC_PORT_DATA);
 			     PINOutput(iic->port,IIC_PORT_DATA);
                             iic->read_start_send = 0;
                             if (iic->clock_state)
                               iic->transfer_state = TRANSFER_RESTART2;
                             iic->clock_state = 1;
                             break;

      case TRANSFER_RESTART2 :  PINHigh(iic->port,IIC_PORT_DATA);
  			     PINOutput(iic->port,IIC_PORT_DATA);
                             iic->clock_state ^= 1;
                             if  (iic->clock_state)
                                 iic->transfer_state = TRANSFER_RESTART3;
                             break;

      case TRANSFER_RESTART3: iic->transfer_state = TRANSFER_START2;
                             break;

      case TRANSFER_STOP3 :
                             PINInput(iic->port,IIC_PORT_DATA);
	                     //PINHigh(iic->port,IIC_PORT_DATA);
	                     //PINOutput(iic->port,IIC_PORT_DATA);
	                     iic->wait_cycles = 4;
			     iic->transfer_state = TRANSFER_STOP4;
                             break;

      case TRANSFER_IDLE:
                             iic->active = false;
                             return false;
      default             :  break;
    }
  return true;
}


int fiq_register_callback(int (*func)(void *arg), void *data);
int fiq_set_time(int time);

void iic_fiq_start_transfer(unsigned int port, unsigned int time)
{
  struct IIC_data_package *iic = &IicCtrl.data_package[port];
  if (time < 50)
  {
      int busy;
      do
      {
        spin_lock(&IicLock);
        ActiveIic = IicNone;
        busy = iic_fiq_handler(iic);
        ActiveIic = CurrentIic;
        spin_unlock(&IicLock);
        udelay(time);
      } while(busy);
      iic_build_active();
  }
  else
  {
    iic->active = true;
    iic_build_active();
    while (iic->active)
      usleep_range(1000, 2000);
    iic_build_active();
  }
}

static void flush(void)
{
  // wait for sound output to drain.
  if (SoundCtrl.WritePtr != SoundCtrl.ReadPtr)
  {
    cp_intc_fiq_enable(true, IRQ_DA8XX_EHRPWM0);
    while (SoundCtrl.WritePtr != SoundCtrl.ReadPtr)
      msleep(1);
  }
}

static void genRamp(int dir)
{
  int rampInc = 1;
  int rampCnt;
  int zeroCnt = SoundCtrl.ZeroVolume;
  int ramp = 100;
  int i;
  // ramp should take .25 second to complete
  rampCnt = SoundCtrl.Freq/4;
  if (rampCnt > SOUND_SAMPLES-1)
    rampCnt = SOUND_SAMPLES-1;
  rampInc = (100*SoundCtrl.ZeroVolume)/rampCnt;
  if (dir < 0)
  {
    rampInc *= -1;
    ramp = zeroCnt*100;
  }
  for(i = 0; i < rampCnt; i++)
  {
    SoundCtrl.Samples[i] = (ramp < 50 ? 1 : (ramp + 50)/100);
    ramp += rampInc;
  }
  //printk("rampInc %d rampCnt %d ramp %d\n", rampInc, rampCnt, ramp);
  SoundCtrl.WritePtr = rampCnt;
  sound_enable();
}


void sound_fiq_enable(u16 *eHRPWM, u32 freq, u32 ticks)
{
  local_fiq_disable();
  SoundCtrl.eHRPWM0 = eHRPWM;
  SoundCtrl.WritePtr = SoundCtrl.ReadPtr = 0;
  SoundCtrl.ZeroVolume = ticks/2;
  SoundCtrl.Ticks = ticks;
  SoundCtrl.Freq = freq;
  SoundCtrl.enabled = false;
  local_fiq_enable();
  // ramp the voltage on the amp up to the zero point
  genRamp(1);
}

int sound_fiq_disable(void)
{
  if (SoundCtrl.eHRPWM0 == NULL) return 1;
  flush();
  if (SoundCtrl.ZeroVolume != 1)
  {
    local_fiq_disable();
    SoundCtrl.WritePtr = SoundCtrl.ReadPtr = 0;
    local_fiq_enable();
    genRamp(-1);
    SoundCtrl.ZeroVolume = 1;
    flush();
  }
  sound_disable();
  SoundCtrl.eHRPWM0 = NULL;
  return 1;
}

u32 sound_fiq_write(s32 vol, s16 *buffer, u32 cnt)
{
  u32 rd = SoundCtrl.ReadPtr;
  u32 wr = SoundCtrl.WritePtr;
  u32 written = 0;
  u32 ticks = SoundCtrl.Ticks;
  if (SoundCtrl.eHRPWM0 == NULL) return cnt;
  while (written < cnt)
  {
    u32 next = (wr+1) % SOUND_SAMPLES;
    int value;
    s16 uv;
    if (next == rd) break;
    uv = buffer[written++];
    value = ((s32)uv*vol)/100;
    value = ((value + 0x7fff)*ticks) >> 16;
    SoundCtrl.Samples[wr] = (u16) value;
    SoundCtrl.WritePtr = wr = next;
  }
  // enable ints to make sure we play the buffer
  sound_enable();
  return written;
}
    
    
void davinci_fiq_handler(void)
{
  static struct IIC_data_package **iic;
  int cause = cp_intc_get_gpir();

  if (cause == IRQ_DA8XX_TINT34_1)
  {
    for (iic=ActiveIic; *iic; iic++)
      iic_fiq_handler(*iic);
  }
    
  if ((SoundCtrl.eHRPWM0 != NULL) && CHECKEvent())
  {
    sound_fiq_handler(NULL);
  }
  // Indicate to interrupt controller that fiq has been handled
  cp_intc_ack_irq(cause);
}

static irqreturn_t ehrpwm_event_irq_handler(int irq, void *data)
{
	CLEAREvent();
//printk("Wrong handler called gpir %x h1pr %x h2pr %x\n", cp_intc_get_gpir(), cp_intc_get_hpir(0), cp_intc_get_hpir(1));
	return IRQ_HANDLED;
}

static int io_fiq_op(void *ref, int release)
{
  if (!release)
  {
    set_fiq_c_handler(davinci_fiq_handler);
  }
  sound_disable();
  iic_disable();
  return 0;
}

static struct fiq_handler io_fiq = {
        .name = "io_fiq",
        .fiq_op = io_fiq_op,
};

void fiq_acquire(void)
{
  int ret;
  /* take control of the fiq interrupt  */
//printk("load acquired cnt %d\n", fiq_acquired);
  if (fiq_acquired++ > 0)
  {
    //printk("fiq already acquired\n");
    return;
  }
//printk("get sound interrupt\n");
  // make sure we have a real handler in place just in case!
  ret = request_irq(IRQ_DA8XX_EHRPWM0, ehrpwm_event_irq_handler,
				0, "ehrpwm_evt", &SoundCtrl);
  if (ret)
  {
    printk("Error failed to get irq %d\n", ret);
  }
//printk("request irq id %x\n", &SoundCtrl);

  local_fiq_disable();
  if (claim_fiq(&io_fiq) == 0)
  {
    io_fiq_op(&io_fiq, 0);
    fiq_acquired = 1;
  }
  fiq_set_time(50);
  local_fiq_enable();
  return;
}

void fiq_release(void)
{
//printk("unload acquired cnt %d\n", fiq_acquired);
  if (--fiq_acquired > 0) return;
  /* release the fiq interrupt */
  local_fiq_disable();
  cp_intc_fiq_enable(false, IRQ_DA8XX_EHRPWM0);
  release_fiq(&io_fiq);
  fiq_acquired = 0;
  local_fiq_enable();
  free_irq(IRQ_DA8XX_EHRPWM0, &SoundCtrl);
}

EXPORT_SYMBOL(iic_fiq_start_transfer);
EXPORT_SYMBOL(IicPortPin);
EXPORT_SYMBOL(IicCtrl);
EXPORT_SYMBOL(sound_fiq_enable);
EXPORT_SYMBOL(sound_fiq_disable);
EXPORT_SYMBOL(sound_fiq_write);
EXPORT_SYMBOL(fiq_acquire);
EXPORT_SYMBOL(fiq_release);
