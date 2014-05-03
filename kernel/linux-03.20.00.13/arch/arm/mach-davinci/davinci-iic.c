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

int iic_fiq_handler(void *data);
int sound_fiq_handler(void *data);
void davinci_fiq_disable(void);

void cp_intc_ack_irq(unsigned int irq);
void cp_intc_fiq_enable(bool enable, unsigned int irq);
void cp_intc_set_channel(unsigned int channel, unsigned int irq);
unsigned int cp_intc_get_gpir(void);
unsigned int cp_intc_get_hpir(int val);

#define BUFFER_SIZE 256
struct IIC_control_t IicCtrl;

// Structure used for Fiq interrupt access to sound data and hardware
#define SOUND_SAMPLES 8000
struct SOUND_control_t
{
  u16 Samples[SOUND_SAMPLES];
  u32 ReadPtr;
  u32 WritePtr;
  u16 *eHRPWM0;
  u32 Ticks;
  u32 Freq;
  u32 ZeroVolume;
};

struct SOUND_control_t SoundCtrl;
bool fiq_acquired = false;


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

int t_index, first[512], last[512];

// Uncomment these defines to time FiQ response time
//#define TIMING_TOTAL 1
//#define TIMING_CHANNEL 1
//#define TIMING_OVERHEAD 1
//#define TIMING_COLLECT_TIMES 1
//#define TIMING_COLLECT_TIMES_VERBOSE 1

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
   


u64 read_cycles_none(void);

void davinci_fiq_handler(void)
{
  int keep_running = 0;
#if defined(TIMING_TOTAL) || defined (TIMING_CHANNEL) 
  PINOutput(2,IIC_PORT_DATA);
#endif

#ifdef TIMING_TOTAL
  PINHigh(2,IIC_PORT_DATA);
#endif

#ifdef TIMING_COLLECT_TIMES
  first[t_index] = read_cycles_none();
#endif

  /* disable further timer interrupts if nobody has any work                                                    
   * or adjust rate according to who still has work
   *
   * CAUTION: it means forground code must disable FIQ around 
   * its own non-atomic INTMSK changes... not common 
   * thankfully and taken care of by the fiq-basis patch                                                        
   */

  //keep_running = iic_fiq_handler(NULL);
  if ((SoundCtrl.eHRPWM0 != NULL) && CHECKEvent())
  {
    keep_running = sound_fiq_handler(NULL);
    cp_intc_ack_irq(IRQ_DA8XX_EHRPWM0);
  }

  // Indicate to interrupt controller that fiq has been handled
  cp_intc_ack_irq(IRQ_DA8XX_TINT34_1);
#ifdef TIMING_OVERHEAD
  PINLow(2,IIC_PORT_DATA);
  PINHigh(2,IIC_PORT_DATA);
  PINLow(2,IIC_PORT_DATA);
  PINHigh(2,IIC_PORT_DATA);
#endif
#ifdef TIMING_TOTAL
  PINLow(2,IIC_PORT_DATA);
#endif

#ifdef TIMING_COLLECT_TIMES
  last[t_index++] = read_cycles_none();
#endif
}

static int io_fiq_op(void *ref, int release)
{
  if (!release)
  {
    set_fiq_c_handler(davinci_fiq_handler);
    cp_intc_fiq_enable(true, IRQ_DA8XX_EHRPWM0);
  }
  else
    cp_intc_fiq_enable(false, IRQ_DA8XX_EHRPWM0);
  return 0;
}

static struct fiq_handler io_fiq = {
        .name = "io_fiq",
        .fiq_op = io_fiq_op,
};

int fiq_acquire(void)
{
  /* take control of the fiq interrupt  */
  if (fiq_acquired)
  {
    printk("fiq already acquired\n");
    return 0;
  }
  local_fiq_disable();
  if (claim_fiq(&io_fiq) == 0)
  {
    io_fiq_op(&io_fiq, 0);
    fiq_acquired = true;
  }
  local_fiq_enable();
  return 0;
}

void fiq_release(void)
{
//return;
  if (!fiq_acquired) return;
  /* release the fiq interrupt */
  local_fiq_disable();
  cp_intc_fiq_enable(false, IRQ_DA8XX_EHRPWM0);
  release_fiq(&io_fiq);
  fiq_acquired = false;
  local_fiq_enable();
}


int sound_fiq_handler(void *data)
{
  if (SoundCtrl.ReadPtr != SoundCtrl.WritePtr)
  {
    SETSoundLevel(SoundCtrl.Samples[SoundCtrl.ReadPtr]);
    SoundCtrl.ReadPtr = (SoundCtrl.ReadPtr + 1) % SOUND_SAMPLES;
  }
  else
  {
    SETSoundLevel(SoundCtrl.ZeroVolume);
  }
  CLEAREvent();
  return 1;
}


int iic_fiq_handler(void *data)
{
  u8 Port;
  struct IIC_data_package *iic;
  u8 restart_timer = false;

  for (Port=0; Port < INPUTS; Port++) {
#ifdef TIMING_CHANNEL
    if (Port & 1) PINHigh(2,IIC_PORT_DATA)
    else PINLow(2,IIC_PORT_DATA);
#endif
    iic = &IicCtrl.data_package[Port];
    if (iic->transfer_state != TRANSFER_IDLE) {
      restart_timer = true;
      
      // Check set high in TRANSFER_STOP2 state
      if (iic->clock_state)
	PINHigh(Port,IIC_PORT_CLOCK)
      else
	PINLow(Port,IIC_PORT_CLOCK);
    }

    switch (iic->transfer_state) {
      case TRANSFER_START  : // Make sure to SYNC into Timer settings 
	                     // to ensure first bit time having full length 
                             iic->transfer_state = TRANSFER_START2;
	                     break;

      case TRANSFER_START2 : // Generate start condition
                             PINLow(Port,IIC_PORT_DATA);
			     PINOutput(Port,IIC_PORT_DATA);
                             iic->clock_state = 0;
                             iic->nacked = false;
                             iic->transfer_state = TRANSFER_ADDR;
                             break;
			     
      case TRANSFER_ADDR  :  iic->data_byte = (iic->addr << 1);
                             // Check if write_lenght = 0? In given case we are to do a read
                             if (iic->write_length)
                               iic->read_start_send = false;
                             else
                               iic->data_byte |= 1;

                             iic->byte = 0;       // Byte is offset one as it's increased by writing address
                             iic->write_length++; // Need to transfer Address as well

      case TRANSFER_DATA :   if (iic->transfer_state == TRANSFER_DATA)
                               iic->data_byte = iic->data[iic->byte-1];
                             iic->transfer_state = TRANSFER_WBIT;
                             iic->bit  = 0x80;
			     PINOutput(Port,IIC_PORT_DATA);

      case TRANSFER_WBIT:  if (!iic->clock_state) {
                               if (iic->data_byte & iic->bit)
                                 PINHigh(Port,IIC_PORT_DATA)
                               else
                                 PINLow(Port,IIC_PORT_DATA);
                               iic->bit >>= 1;
                             }

                             if ((!iic->bit) && (iic->clock_state))
                             {
                               iic->byte++;
                               iic->write_length--;
                               iic->transfer_state = TRANSFER_RACK;
                             }
                             iic->clock_state ^= 1;
                             break;

      case TRANSFER_READ  :  PINInput(Port,IIC_PORT_DATA);
                             iic->transfer_state = TRANSFER_RBIT;
                             iic->bit  = 0x80;
                             iic->data_byte = 0;

      case TRANSFER_RBIT :   if (iic->clock_state) {
                               iic->data_byte |= PINRead(Port, IIC_PORT_DATA)? iic->bit:0;
                               iic->bit >>= 1;

                               if (!iic->bit)
                               {
                                 iic->data[iic->byte-1] = iic->data_byte;
                                 iic->byte++;
                                 iic->read_length--;
                                 iic->transfer_state = TRANSFER_WACK;
                               }
                             }
                             iic->clock_state ^= 1;
                             break;

      case TRANSFER_RACK  :  if (!iic->clock_state)
                               PINInput(Port,IIC_PORT_DATA)
                             else {

                               if (PINRead(Port, IIC_PORT_DATA) == 0) {
                                 if (iic->write_length) {
				   iic->wait_cycles = 4;
                                   iic->transfer_state = TRANSFER_WAIT;
				 }
                                 else if (iic->read_start_send) {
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
                                 PINLow(Port,IIC_PORT_DATA)  // ACK
                               else
                                 PINHigh(Port,IIC_PORT_DATA);  // NACK the last one
			       PINOutput(Port,IIC_PORT_DATA);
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

      case TRANSFER_STOP  :  if (iic->read_length) {
                               PINLow(Port,IIC_PORT_DATA);
 			       PINOutput(Port,IIC_PORT_DATA);
			     }
                             else
                               PINInput(Port,IIC_PORT_DATA);

                             if (iic->clock_state)
                               iic->transfer_state = TRANSFER_STOP2;
                             iic->clock_state = 1;
                             break;

      case TRANSFER_STOP2 :  //PINHigh(Port,IIC_PORT_DATA);
                             if (iic->nacked)
                                 iic->transfer_state = TRANSFER_STOP3;
                             else if (iic->read_length) {
                               PINHigh(Port,IIC_PORT_DATA);
  			       PINOutput(Port,IIC_PORT_DATA);
                               iic->clock_state ^= 1;
                               if  (iic->clock_state) {
                                 iic->transfer_state = TRANSFER_RESTART;
                                 iic->read_start_send = true;
                               }
                             }
                             else
                               iic->transfer_state = TRANSFER_STOP3;
                             break;

      case TRANSFER_RESTART: iic->transfer_state = TRANSFER_START2;
                             break;

      case TRANSFER_STOP3 :  PINInput(Port,IIC_PORT_DATA);
	                     //PINHigh(Port,IIC_PORT_DATA);
	                     //PINOutput(Port,IIC_PORT_DATA);
			     iic->transfer_state = TRANSFER_IDLE;
      case TRANSFER_IDLE:

      default             :  break;
    }
  }

  return (restart_timer);
}


int fiq_register_callback(int (*func)(void *arg), void *data);
int fiq_set_time(int time);

void iic_fiq_start_transfer(unsigned int time, bool fiq_nirq)
{
#ifdef TIMING_COLLECT_TIMES
  int i=0, fiq_cycles=0, fiq_cycles_total=0, cycles_total=0;

  // Print statistics from last FIQ transfer
#ifdef TIMING_COLLECT_TIMES_VERBOSE
  if (first[0]) printk("UsedInFiqLast: ");
#endif

  while(first[i]) {
    fiq_cycles = last[i] - first[i];
#ifdef TIMING_COLLECT_TIMES_VERBOSE
    printk("%d ", fiq_cycles);
#endif
    fiq_cycles_total += fiq_cycles;
    i++;
  }
#ifdef TIMING_COLLECT_TIMES_VERBOSE
  if (first[0]) printk("\n");
#endif

  if (first[0]) {
    cycles_total = last[i-1] - first[0];
    printk("UsedInFiqTotal = %d, CyclesTotal=%d, Percentage=%d\n",
	   fiq_cycles_total, cycles_total, fiq_cycles_total*100/cycles_total);
  }
  // Prepare collecting data in next transfer 
  t_index = 0;
  memset(first,0, sizeof(first));
  memset(last, 0, sizeof(last));
#endif

  // Set FiQ period time
  fiq_set_time(time);
  
  // Decide to run FiQ functionality as FIQ or in ordinary IRQ
  if (fiq_nirq) {
    fiq_acquire();
  } else {
    fiq_register_callback(&iic_fiq_handler, NULL);
    /*cp_intc_set_channel(2, IRQ_DA8XX_TINT34_1);*/
    //cp_intc_fiq_enable(true, IRQ_DA8XX_TINT34_1);
  }
}

void genRamp(int dir)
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
  printk("rampInc %d rampCnt %d ramp %d\n", rampInc, rampCnt, ramp);
  SoundCtrl.WritePtr = rampCnt;
}

static irqreturn_t ehrpwm_event_irq_handler(int irq, void *data)
{
	CLEAREvent();
printk("Wrong handler called gpir %x h1pr %x h2pr %x\n", cp_intc_get_gpir(), cp_intc_get_hpir(0), cp_intc_get_hpir(1));
	return IRQ_HANDLED;
}

void sound_fiq_enable(u16 *eHRPWM, u32 freq, u32 ticks)
{
  int ret;
  SoundCtrl.eHRPWM0 = eHRPWM;
  ret = request_irq(IRQ_DA8XX_EHRPWM0, ehrpwm_event_irq_handler,
				0, "ehrpwm_evt", eHRPWM);
  if (ret)
  {
    printk("Error failed to get irq %d\n", ret);
  }
printk("request irq id %x\n", eHRPWM);

  local_fiq_disable();
  SoundCtrl.WritePtr = SoundCtrl.ReadPtr = 0;
  SoundCtrl.ZeroVolume = ticks/2;
  SoundCtrl.Ticks = ticks;
  SoundCtrl.Freq = freq;
  local_fiq_enable();
  // ramp the voltage on the amp up to the zero point
  genRamp(1);
  fiq_acquire();
}

int sound_fiq_disable(void)
{
  if (SoundCtrl.eHRPWM0 == NULL) return 1;
  if (SoundCtrl.WritePtr != SoundCtrl.ReadPtr) return 0;
  if (SoundCtrl.ZeroVolume != 1)
  {
    local_fiq_disable();
    SoundCtrl.WritePtr = SoundCtrl.ReadPtr = 0;
    local_fiq_enable();
    genRamp(-1);
    SoundCtrl.ZeroVolume = 1;
    return 0;
  }
printk("free irq id %x\n", SoundCtrl.eHRPWM0);
  fiq_release();
  free_irq(IRQ_DA8XX_EHRPWM0, SoundCtrl.eHRPWM0);
  SoundCtrl.eHRPWM0 = NULL;
  return 1;
}

u32 sound_fiq_write(s32 vol, s16 *buffer, u32 cnt)
{
  u32 rd = SoundCtrl.ReadPtr;
  u32 wr = SoundCtrl.WritePtr;
  u32 written = 0;
  u32 ticks = SoundCtrl.Ticks;
  while (written < cnt)
  {
    u32 next = (wr+1) % SOUND_SAMPLES;
    int value;
    s16 uv;
    if (next == rd) return written;
    uv = buffer[written++];
    value = ((s32)uv*vol)/100;
    value = ((value + 0x7fff)*ticks) >> 16;
    SoundCtrl.Samples[wr] = (u16) value;
    SoundCtrl.WritePtr = wr = next;
  }
  return written;
}
    
    
EXPORT_SYMBOL(iic_fiq_start_transfer);
EXPORT_SYMBOL(IicPortPin);
EXPORT_SYMBOL(IicCtrl);
EXPORT_SYMBOL(sound_fiq_enable);
EXPORT_SYMBOL(sound_fiq_disable);
EXPORT_SYMBOL(sound_fiq_write);
