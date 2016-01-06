/*
 * LEGO® MINDSTORMS EV3
 *
 * Copyright (C) 2010-2013 The LEGO Group
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301, USA.
 */


/*! \page IicModule IIC Module
 *
 *  <hr size="1"/>
 *
 *  Manages communication with intelligent IIC devices on an input port.\n
 *
 *-  \subpage IicDriver
 *-  \subpage IicModuleMemory
 *-  \subpage IicModuleResources
 *
 */


/*! \page IicDriver IIC Device Controller
 *
 *  <hr size="1"/>
 *
 *  Manages the sequence necessary when adding a IIC devices to an input port.\n
 *
 * \n
 *
 *  The IIC Device Controller gets information from the DCM driver \ref DcmDriver "Device Detection Manager Driver"
 *  about the port state and when the DCM driver detects a IIC device on the port the sequence below the following defines
 *  is started inside the IIC Device Controller.
 *
 * \verbatim
*/

/*!
\endverbatim
 *
 *  \n
 */




#include  <asm/types.h>


#define   HW_ID_SUPPORT

#include  "../../lms2012/source/lms2012.h"
#include  "../../lms2012/source/am1808.h"

#ifndef    DISABLE_FIQ_IIC
#include "d_iic.h"
#endif

#ifdef    DEBUG
#define   DEBUG_D_IIC
#endif
#ifdef    DEBUG_D_IIC
#define   DEBUG_IIC_WRITE
#define   HIGHDEBUG
#define   DEBUG_TRACE_MODE_CHANGE
#endif



#define   MODULE_NAME                   "iic_module"
#define   DEVICE1_NAME                  IIC_DEVICE

static    int  ModuleInit(void);
static    void ModuleExit(void);

#define   __USE_POSIX

#include  <linux/kernel.h>
#include  <linux/fs.h>

#include  <linux/sched.h>



#include  <linux/circ_buf.h>
#include  <linux/hrtimer.h>

#include  <linux/mm.h>
#include  <linux/hrtimer.h>

#include  <linux/init.h>
#include  <linux/uaccess.h>
#include  <linux/debugfs.h>

#include  <linux/ioport.h>
#include  <asm/gpio.h>
#include  <asm/io.h>
#include  <linux/module.h>
#include  <linux/miscdevice.h>
#include  <asm/uaccess.h>

MODULE_LICENSE("GPL");
MODULE_AUTHOR("The LEGO Group");
MODULE_DESCRIPTION(MODULE_NAME);
MODULE_SUPPORTED_DEVICE(DEVICE1_NAME);

module_init(ModuleInit);
module_exit(ModuleExit);



#define   NO_OF_IIC_PORTS             INPUTS


extern    INPIN IicPortPin[NO_OF_IIC_PORTS][IIC_PORT_PINS];

int       Hw = 0;

/*! \page IicModuleResources Gpios and Resources used for Module
 *
 *  Describes use of gpio and resources\n
 *
 *  \verbatim
 */


INPIN     EP2_IicPortPin[][IIC_PORT_PINS] =
{
  { // Input port 1
    { GP8_11 , NULL, 0 }, // Buffer disable
    { GP1_0  , NULL, 0 }, // Buffer R/W
    { GP0_2  , NULL, 0 }, // Pin 5  - Digital input/output // CLOCK
    { GP0_15 , NULL, 0 }, // Pin 6  - Digital output  // DATA
  },
  { // Input port 2
    { GP8_14 , NULL, 0 }, // Buffer disable
    { GP8_3  , NULL, 0 }, // Buffer R/W
    { GP0_14 , NULL, 0 }, // Pin 5  - Digital input/output // CLOCK
    { GP0_13 , NULL, 0 }, // Pin 6  - Digital output  // DATA
  },
  { // Input port 3
    { GP7_9  , NULL, 0 }, // Buffer disable
    { GP1_12 , NULL, 0 }, // Buffer R/W
    { GP0_12 , NULL, 0 }, // Pin 5  - Digital input/output // CLOCK
    { GP1_14 , NULL, 0 }, // Pin 6  - Digital output  // DATA
  },
  { // Input port 4
    { GP7_10 , NULL, 0 }, // Buffer disable
    { GP1_11 , NULL, 0 }, // Buffer R/W
    { GP0_1  , NULL, 0 }, // Pin 5  - Digital input/output // CLOCK
    { GP1_15 , NULL, 0 }, // Pin 6  - Digital output  // DATA
  },
};


INPIN     FINALB_IicPortPin[][IIC_PORT_PINS] =
{
  { // Input port 1
    { GP8_11 , NULL, 0 }, // Buffer disable
    { GP1_0  , NULL, 0 }, // Buffer R/W
    { GP0_2  , NULL, 0 }, // Pin 5  - Digital input/output // CLOCK
    { GP0_15 , NULL, 0 }, // Pin 6  - Digital output  // DATA
  },
  { // Input port 2
    { GP8_14 , NULL, 0 }, // Buffer disable
    { GP8_3  , NULL, 0 }, // Buffer R/W
    { GP0_14 , NULL, 0 }, // Pin 5  - Digital input/output // CLOCK
    { GP0_13 , NULL, 0 }, // Pin 6  - Digital output  // DATA
  },
  { // Input port 3
    { GP7_9  , NULL, 0 }, // Buffer disable
    { GP1_12 , NULL, 0 }, // Buffer R/W
    { GP0_12 , NULL, 0 }, // Pin 5  - Digital input/output // CLOCK
    { GP1_14 , NULL, 0 }, // Pin 6  - Digital output  // DATA
  },
  { // Input port 4
    { GP7_10 , NULL, 0 }, // Buffer disable
    { GP1_11 , NULL, 0 }, // Buffer R/W
    { GP1_13 , NULL, 0 }, // Pin 5  - Digital input/output // CLOCK
    { GP1_15 , NULL, 0 }, // Pin 6  - Digital output  // DATA
  },
};


INPIN     FINAL_IicPortPin[][IIC_PORT_PINS] =
{
  { // Input port 1
    { GP8_11 , NULL, 0 }, // Buffer disable
    { GP0_2  , NULL, 0 }, // Buffer R/W
    { GP0_2  , NULL, 0 }, // Pin 5  - Digital input/output // CLOCK
    { GP0_15 , NULL, 0 }, // Pin 6  - Digital output  // DATA
  },
  { // Input port 2
    { GP8_14 , NULL, 0 }, // Buffer disable
    { GP0_14 , NULL, 0 }, // Buffer R/W
    { GP0_14 , NULL, 0 }, // Pin 5  - Digital input/output // CLOCK
    { GP0_13 , NULL, 0 }, // Pin 6  - Digital output  // DATA
  },
  { // Input port 3
    { GP7_9  , NULL, 0 }, // Buffer disable
    { GP0_12 , NULL, 0 }, // Buffer R/W
    { GP0_12 , NULL, 0 }, // Pin 5  - Digital input/output // CLOCK
    { GP1_14 , NULL, 0 }, // Pin 6  - Digital output  // DATA
  },
  { // Input port 4
    { GP7_10 , NULL, 0 }, // Buffer disable
    { GP1_13 , NULL, 0 }, // Buffer R/W
    { GP0_13 , NULL, 0 }, // Pin 5  - Digital input/output // CLOCK
    { GP1_15 , NULL, 0 }, // Pin 6  - Digital output  // DATA
  },
};



/*  \endverbatim
 *  \n
 */


#define   PUDisable                     iowrite32(ioread32(da8xx_syscfg1_base + 0x0C) & ~0xFFFFFFFF,da8xx_syscfg1_base + 0x0C)

INPIN     *pIicPortPin[] =
{
  [FINAL]     =   (INPIN*)&FINAL_IicPortPin[0],    //  FINAL   platform
  [FINALB]    =   (INPIN*)&FINALB_IicPortPin[0],   //  FINALB  platform
  [EP2]       =   (INPIN*)&EP2_IicPortPin[0],      //  EP2     platform
};


//*****************************************************************************

static void __iomem *GpioBase;

void SetGpio(int Pin)
{
  int Tmp = 0;
  void __iomem *Reg;

  if (Pin >= 0)
  {
    // unlock
    REGUnlock;

    while ((MuxRegMap[Tmp].Pin != -1) && (MuxRegMap[Tmp].Pin != Pin))
    {
      Tmp++;
    }
    if (MuxRegMap[Tmp].Pin == Pin)
    {
      Reg = da8xx_syscfg0_base + 0x120 + (MuxRegMap[Tmp].MuxReg << 2);

      *(u32*) Reg &= MuxRegMap[Tmp].Mask;
      *(u32*) Reg |= MuxRegMap[Tmp].Mode;
#ifdef DEBUG
      printk("    GP%d_%-2d  0x%08X and 0x%08X or 0x%08X\n",(Pin >> 4),(Pin & 0x0F),(u32)Reg, MuxRegMap[Tmp].Mask, MuxRegMap[Tmp].Mode);
#endif
    }
    else
    {
      printk("*   GP%d_%-2d  ********* ERROR not found *********\n", (Pin >> 4),
          (Pin & 0x0F));
    }
    // lock
    REGLock;
  }
}

void InitGpio(void)
{
  int Port;
  int Pin;

  memcpy(IicPortPin, pIicPortPin[Hw], sizeof(EP2_IicPortPin));

#ifdef DEBUG
  printk("\n\n");
  printk("FINALB_IicPortPin            = %p\n",FINALB_IicPortPin);
  printk("pIicPortPin[Hw]              = %p\n",pIicPortPin[Hw]);
  printk("sizeof(INPIN)                = %d\n",sizeof(INPIN));
  printk("sizeof(EP2_IicPortPin)       = %d\n",sizeof(EP2_IicPortPin));

#endif

  if (memcmp((const void*) IicPortPin, (const void*) pIicPortPin[Hw],
      sizeof(EP2_IicPortPin)) != 0)
  {
    printk("%s IicPortPin tabel broken!\n", MODULE_NAME);
  }

  for (Port = 0; Port < NO_OF_IIC_PORTS; Port++)
  {
#ifdef DEBUG
    printk("  Iic   port %d\n",Port + 1);
#endif
    for (Pin = 0; Pin < IIC_PORT_PINS; Pin++)
    {
      if ((Port != DEBUG_UART) || (Pin != IIC_PORT_BUFFER))
      {
        if (IicPortPin[Port][Pin].Pin >= 0)
        {
          IicPortPin[Port][Pin].pGpio =
              (struct gpio_controller *__iomem)(GpioBase
                  + ((IicPortPin[Port][Pin].Pin >> 5) * 0x28) + 0x10);
          IicPortPin[Port][Pin].Mask =
              (1 << (IicPortPin[Port][Pin].Pin & 0x1F));

          SetGpio(IicPortPin[Port][Pin].Pin);
        }
      }
    }
  }

  // unlock
  REGUnlock;

  // Disable pull up/down
  PUDisable;

  // lock
  REGLock;
}

// FIQ Interface **************************************************************


#include  <linux/circ_buf.h>
#include  <linux/delay.h>


extern struct IIC_control_t IicCtrl;
extern void iic_fiq_start_transfer(unsigned int port, unsigned int time);
extern void fiq_acquire(void);
extern void fiq_release(void);

static struct file *OpenedBy[INPUTS];

static void IicPortDisable(UBYTE Port)
{

  IicCtrl.port_enabled &= ~(1 << Port);

  if (Port != DEBUG_UART)
  {
    PINHigh(Port, IIC_PORT_BUFFER_CTRL);
  }
  PINInput(Port, IIC_PORT_DATA);
  PINInput(Port, IIC_PORT_CLOCK);

}

static void IicPortEnable(UBYTE Port)
{
  SetGpio(IicPortPin[Port][IIC_PORT_BUFFER].Pin);

  PINHigh(Port, IIC_PORT_BUFFER_CTRL);
  PINHigh(Port, IIC_PORT_BUFFER);
  PINHigh(Port, IIC_PORT_CLOCK);
  PINHigh(Port, IIC_PORT_DATA);
  PINOutput(Port, IIC_PORT_BUFFER_CTRL);
  PINOutput(Port, IIC_PORT_BUFFER);
  PINInput(Port, IIC_PORT_CLOCK);
  PINInput(Port, IIC_PORT_DATA);

  IicCtrl.data_package[Port].clock_state = 1;
  IicCtrl.port_enabled |= (1 << Port);

}
#define USEBUFFER
//#define USEIOPORT

#ifdef ENDHIGH
static inline int IicRaiseClock(UBYTE Port, ULONG delay)
{
  int timeout = 0;
#ifdef USEBUFFER
  // apply active pullup on clock line
  PINHigh(Port,IIC_PORT_BUFFER);
  PINLow(Port,IIC_PORT_BUFFER_CTRL);
#endif
#ifdef USEIOPORT
  PINHigh(Port, IIC_PORT_CLOCK);
  PINOutput(Port, IIC_PORT_CLOCK);
#endif
  udelay(1);
#ifdef USEBUFFER
  // remove pullup and check for clock stretch
  PINHigh(Port,IIC_PORT_BUFFER_CTRL);
#endif
#ifdef USEIOPORT
  // remove pullup and check for clock stretch
  PINInput(Port, IIC_PORT_CLOCK);
#endif
  udelay(1);
  while(PINRead(Port, IIC_PORT_CLOCK) == 0)
  {
    if (timeout++ > 100)
      return -1;
#ifdef USEBUFFER
    PINLow(Port,IIC_PORT_BUFFER_CTRL);
#endif
#ifdef USEIOPORT
    PINOutput(Port, IIC_PORT_CLOCK);
#endif
    udelay(1);
#ifdef USEBUFFER
    PINHigh(Port,IIC_PORT_BUFFER_CTRL);
#endif
#ifdef USEIOPORT
    PINInput(Port, IIC_PORT_CLOCK);
#endif
    udelay(1);
  }
  udelay(delay - (timeout > 0 ? 0 : 2));
  return 0;
}

static int IicClockLow(UBYTE Port, ULONG delay, int data)
{
#ifdef USEBUFFER
  PINLow(Port,IIC_PORT_BUFFER);
  PINLow(Port,IIC_PORT_BUFFER_CTRL);
#endif
#ifdef USEIOPORT
  PINLow(Port, IIC_PORT_CLOCK);
  PINOutput(Port, IIC_PORT_CLOCK);
#endif
  delay--;
  udelay((delay+1)/2);

  if (data)
    // Apply active pullup to data line
    PINHigh(Port, IIC_PORT_DATA)
  else
    PINLow(Port, IIC_PORT_DATA);
  PINOutput(Port, IIC_PORT_DATA);

  udelay(delay - (delay+1)/2);
  return 0;
}


static int IicClockHigh(UBYTE Port, ULONG delay, int data)
{
  int ret1, ret2;
  if (data)
    PINInput(Port, IIC_PORT_DATA);
  udelay(1);
  ret1 = PINRead(Port, IIC_PORT_DATA);
  if (data)
    PINOutput(Port, IIC_PORT_DATA);
  if (IicRaiseClock(Port, delay - 2) < 0) return -1;
  //if (IicRaiseClock(Port, delay) < 0) return -1;
  // turn off active pullup
  if (data)
    PINInput(Port, IIC_PORT_DATA);
  udelay(1);
  ret2 = PINRead(Port, IIC_PORT_DATA);
  if (ret1 != ret2) printk("ret 1 %x ret2 %x\n", ret1, ret2);
  if (ret1 != ret2) return -1;
  return ret2;
  /*
  if (IicRaiseClock(Port, delay - 1) < 0) return -1;

  // turn off active pullup
  if (data)
    PINInput(Port, IIC_PORT_DATA);
  udelay(1);
  return PINRead(Port, IIC_PORT_DATA);
  */
}

static int IicStart(UBYTE Port, ULONG delay)
{
  if (IicRaiseClock(Port, (delay+1)/2) < 0) return -1;
  if (PINRead(Port, IIC_PORT_DATA) != 1) return -1;
  PINLow(Port, IIC_PORT_DATA);
  PINOutput(Port, IIC_PORT_DATA);
  udelay(delay - (delay+1)/2);
  return 0;
}

static int IicStop(UBYTE Port, ULONG delay)
{
  if (IicRaiseClock(Port, (delay+1)/2) < 0)
  {
    // make sure data line is released
    PINInput(Port, IIC_PORT_DATA);
    return -1;
  }
  // active pullup
  PINHigh(Port, IIC_PORT_DATA);
  udelay(delay - (delay+1)/2);
  PINInput(Port, IIC_PORT_DATA);
  udelay(1);
  if (PINRead(Port, IIC_PORT_DATA) != 1) return -1;
  return 0;
}

static void IicReset(UBYTE Port, ULONG delay)
{
  IicClockLow(Port, delay, 0);
  IicStop(Port, delay);

}

static int IicWriteBit(UBYTE Port, ULONG delay, int bit)
{
  if (IicClockLow(Port, delay, bit) < 0) return -1;
  if (IicClockHigh(Port, delay, bit) != bit) return -1;
  //if (IicClockHigh(Port, delay, bit) < 0) return -1;
  return 0;
}

static int IicReadBit(UBYTE Port, ULONG delay)
{
  //printk("read\n");
  if (IicClockLow(Port, delay, 1) < 0) return -1;
  return IicClockHigh(Port, delay, 1);
}

static int IicWriteByte(UBYTE Port, ULONG delay, int val)
{
  int bit = 0x80;
  int ack;
  while(bit != 0)
  {
    if (IicWriteBit(Port, delay, (val & bit) != 0) < 0)
      return -1;
    bit = bit >> 1;
  }
  ack = IicReadBit(Port, delay);
  if (ack < 0) return -1;
  if (ack == 1) return -2;
  return 0;
}


static int IicReadByte(UBYTE Port, ULONG delay, int last)
{
  int val = 0;
  int bit = 0x80;
  while(bit)
  {
    int ret = IicReadBit(Port, delay);
    if (ret < 0) return -1;
    val = val | (ret != 0 ? bit : 0);
    bit = bit >> 1;
  }
  if (IicWriteBit(Port, delay, last) < 0) return -1;
  return val;
}


/*
static int IicTransaction(UBYTE Port, ULONG delay, DATA8 addr, DATA8 *out, int outLen, DATA8 *in, int inLen)
{
  int ret;
  int i;

  PINHigh(Port,IIC_PORT_BUFFER_CTRL);
  PINInput(Port, IIC_PORT_CLOCK);
  PINInput(Port, IIC_PORT_DATA);
  if (IicStart(Port, delay) < 0) return -1;
  // do we have data to write ?
  if (outLen > 0)
  {
    // send address
    ret = IicWriteByte(Port, delay, addr);
    if (ret < 0) return ret;
    // send data
    for(i = 0; i < outLen; i++)
    {
      ret = IicWriteByte(Port, delay, out[i]);
      if (ret < 0) return ret;
    }
    if (inLen > 0)
    {
      if (IicClockLow(Port, delay, 1) < 0) return -1;
      if (IicStart(Port, delay) < 0) return -1;
    }
  }
  if (inLen > 0)
  {
    // send address
    ret = IicWriteByte(Port, delay, addr|1);
    if (ret < 0) return ret;
    // send data
    inLen--;
    for(i = 0; i <= inLen; i++)
    {
      ret = IicReadByte(Port, delay, i == inLen);
      if (ret < 0) return ret;
      in[i] = ret;
    }
  }
  if (IicClockLow(Port, delay, 0) < 0) return -1;
  if (IicStop(Port, delay) < 0) return -1;
  return 0;
}
*/
static int IicTransaction(UBYTE Port, ULONG delay, DATA8 addr, DATA8 *out, int outLen, DATA8 *in, int inLen)
{
  int ret;
  int i;
  unsigned long flags;
  PINHigh(Port,IIC_PORT_BUFFER_CTRL);
  PINInput(Port, IIC_PORT_CLOCK);
  PINInput(Port, IIC_PORT_DATA);
  local_irq_save(flags);
  ret = IicStart(Port, delay);
  // do we have data to write ?
  if (ret >= 0 && outLen > 0)
  {
    // send address
    ret = IicWriteByte(Port, delay, addr);
    // send data
    for(i = 0; ret >= 0 && i < outLen; i++)
    {
      ret = IicWriteByte(Port, delay, out[i]);
    }
    if (ret >= 0 && inLen > 0)
    {
      ret = IicClockLow(Port, delay, 1);
      if (ret >= 0)
      {
        local_irq_restore(flags);
        udelay(1);
        local_irq_save(flags);
        ret = IicStart(Port, delay);
      }
    }
  }
  if (ret >= 0 && inLen > 0)
  {
    // send address
    ret = IicWriteByte(Port, delay, addr|1);
    // send data
    inLen--;
    for(i = 0; ret >= 0 && i <= inLen; i++)
    {
      ret = IicReadByte(Port, delay, i == inLen);
      in[i] = ret;
    }
  }
  if (ret >= 0)
  {
    ret = IicClockLow(Port, delay, 0);
    if (ret >= 0)
      ret = IicStop(Port, delay);
  }
  if (ret < 0)
    IicReset(Port, delay);
  local_irq_restore(flags);
  return ret;
}

#else
static inline int IicRaiseClock(UBYTE Port, ULONG delay)
{
  int timeout = 0;
#ifdef USEBUFFER
  // apply active pullup on clock line
  PINHigh(Port,IIC_PORT_BUFFER);
  PINLow(Port,IIC_PORT_BUFFER_CTRL);
#endif
#ifdef USEIOPORT
  PINHigh(Port, IIC_PORT_CLOCK);
  PINOutput(Port, IIC_PORT_CLOCK);
#endif
  udelay(1);
#ifdef USEBUFFER
  // remove pullup and check for clock stretch
  PINHigh(Port,IIC_PORT_BUFFER_CTRL);
#endif
#ifdef USEIOPORT
  // remove pullup and check for clock stretch
  PINInput(Port, IIC_PORT_CLOCK);
#endif
  udelay(1);
  while(PINRead(Port, IIC_PORT_CLOCK) == 0)
  {
    if (timeout++ > 100)
      return -1;
#ifdef USEBUFFER
    PINLow(Port,IIC_PORT_BUFFER_CTRL);
#endif
#ifdef USEIOPORT
    PINOutput(Port, IIC_PORT_CLOCK);
#endif
    udelay(1);
#ifdef USEBUFFER
    PINHigh(Port,IIC_PORT_BUFFER_CTRL);
#endif
#ifdef USEIOPORT
    PINInput(Port, IIC_PORT_CLOCK);
#endif
    udelay(1);
  }
  udelay(delay - (timeout > 0 ? 0 : 2));
  return 0;
}

static int IicLowerClock(UBYTE Port, ULONG delay)
{
#ifdef USEBUFFER
  PINLow(Port,IIC_PORT_BUFFER);
  PINLow(Port,IIC_PORT_BUFFER_CTRL);
#endif
#ifdef USEIOPORT
  PINLow(Port, IIC_PORT_CLOCK);
  PINOutput(Port, IIC_PORT_CLOCK);
#endif
  udelay(delay);
  return 0;
}


static int IicTransferBit(UBYTE Port, ULONG delay, int data)
{
  int ret1, ret2;
  if (data)
    // Apply active pullup to data line
    PINHigh(Port, IIC_PORT_DATA)
  else
    PINLow(Port, IIC_PORT_DATA);
  PINOutput(Port, IIC_PORT_DATA);

  //udelay(2*delay - 1);
  udelay(delay - 1);
  //if (data)
    //PINInput(Port, IIC_PORT_DATA);
  //udelay(1);
  //ret1 = PINRead(Port, IIC_PORT_DATA);
  //if (data)
    //PINOutput(Port, IIC_PORT_DATA);
  if (IicRaiseClock(Port, 2) < 0) return -1;
/*
  if (data)
    PINInput(Port, IIC_PORT_DATA);
  udelay(1);
  ret1 = PINRead(Port, IIC_PORT_DATA);
  if (data)
    PINOutput(Port, IIC_PORT_DATA);
  udelay(1);
  //if (IicRaiseClock(Port, delay) < 0) return -1;
  // turn off active pullup
   */
  if (data)
    PINInput(Port, IIC_PORT_DATA);
  udelay(2);
  ret1 = ret2 = PINRead(Port, IIC_PORT_DATA);
  if (ret1 != ret2) printk("ret 1 %x ret2 %x\n", ret1, ret2);
  if (ret1 != ret2) return -1;
  IicLowerClock(Port, 1);
  return ret2;
}

static int IicStart(UBYTE Port, ULONG delay)
{
  if (IicRaiseClock(Port, (delay+1)/2) < 0) return -1;
  if (PINRead(Port, IIC_PORT_DATA) != 1) return -1;
  PINLow(Port, IIC_PORT_DATA);
  PINOutput(Port, IIC_PORT_DATA);
  udelay(delay - (delay+1)/2);
  IicLowerClock(Port, 1);
  return 0;
}

static int IicStop(UBYTE Port, ULONG delay)
{
  PINLow(Port, IIC_PORT_DATA);
  PINOutput(Port, IIC_PORT_DATA);
  udelay(delay - 1);
  if (IicRaiseClock(Port, (delay+1)/2) < 0)
  {
    // make sure data line is released
    PINInput(Port, IIC_PORT_DATA);
    return -1;
  }
  // active pullup
  PINHigh(Port, IIC_PORT_DATA);
  udelay(delay - (delay+1)/2 - 1);
  PINInput(Port, IIC_PORT_DATA);
  udelay(1);
  if (PINRead(Port, IIC_PORT_DATA) != 1) return -1;
  return 0;
}

static void IicReset(UBYTE Port, ULONG delay)
{
  IicLowerClock(Port, delay - 1);
  IicStop(Port, delay);

}

static int IicWriteBit(UBYTE Port, ULONG delay, int bit)
{
  //if (IicClockHigh(Port, delay, bit) != bit) return -1;
  //if (IicClockLow(Port, delay) < 0) return -1;
  //return 0;
  if (IicTransferBit(Port, delay, bit) != bit) return -1;
  return 0;
}

static int IicReadBit(UBYTE Port, ULONG delay)
{
  //int ret = IicClockHigh(Port, delay, 1);
  //if (ret < 0) return ret;
  //if (IicClockLow(Port, delay) < 0) return -1;
  //return ret;
  return IicTransferBit(Port, delay, 1);

}

static int IicWriteByte(UBYTE Port, ULONG delay, int val)
{
  int bit = 0x80;
  int ack;
  while(bit != 0)
  {
    if (IicWriteBit(Port, delay, (val & bit) != 0) < 0)
      return -1;
    bit = bit >> 1;
  }
  ack = IicReadBit(Port, delay);
  if (ack < 0) return -1;
  if (ack == 1) return -2;
  return 0;
}


static int IicReadByte(UBYTE Port, ULONG delay, int last)
{
  int val = 0;
  int bit = 0x80;
  while(bit)
  {
    int ret = IicReadBit(Port, delay);
    if (ret < 0) return -1;
    val = val | (ret != 0 ? bit : 0);
    bit = bit >> 1;
  }
  if (IicWriteBit(Port, delay, last) < 0) return -1;
  return val;
}


/*
static int IicTransaction(UBYTE Port, ULONG delay, DATA8 addr, DATA8 *out, int outLen, DATA8 *in, int inLen)
{
  int ret;
  int i;

  PINHigh(Port,IIC_PORT_BUFFER_CTRL);
  PINInput(Port, IIC_PORT_CLOCK);
  PINInput(Port, IIC_PORT_DATA);
  if (IicStart(Port, delay) < 0) return -1;
  // do we have data to write ?
  if (outLen > 0)
  {
    // send address
    ret = IicWriteByte(Port, delay, addr);
    if (ret < 0) return ret;
    // send data
    for(i = 0; i < outLen; i++)
    {
      ret = IicWriteByte(Port, delay, out[i]);
      if (ret < 0) return ret;
    }
    if (inLen > 0)
    {
      if (IicClockLow(Port, delay, 1) < 0) return -1;
      if (IicStart(Port, delay) < 0) return -1;
    }
  }
  if (inLen > 0)
  {
    // send address
    ret = IicWriteByte(Port, delay, addr|1);
    if (ret < 0) return ret;
    // send data
    inLen--;
    for(i = 0; i <= inLen; i++)
    {
      ret = IicReadByte(Port, delay, i == inLen);
      if (ret < 0) return ret;
      in[i] = ret;
    }
  }
  if (IicClockLow(Port, delay, 0) < 0) return -1;
  if (IicStop(Port, delay) < 0) return -1;
  return 0;
}
*/
static int IicTransaction(UBYTE Port, ULONG delay, DATA8 addr, DATA8 *out, int outLen, DATA8 *in, int inLen)
{
  int ret;
  int i;
  unsigned long flags;
  PINHigh(Port,IIC_PORT_BUFFER_CTRL);
  PINInput(Port, IIC_PORT_CLOCK);
  PINInput(Port, IIC_PORT_DATA);
  local_irq_save(flags);
  ret = IicStart(Port, delay);
  // do we have data to write ?
  if (ret >= 0 && outLen > 0)
  {
    // send address
    ret = IicWriteByte(Port, delay, addr);
    // send data
    for(i = 0; ret >= 0 && i < outLen; i++)
    {
      ret = IicWriteByte(Port, delay, out[i]);
    }
    if (ret >= 0 && inLen > 0)
    {
      local_irq_restore(flags);
      udelay((delay+1)/2);
      local_irq_save(flags);
      ret = IicStart(Port, delay);
    }
  }
  if (ret >= 0 && inLen > 0)
  {
    // send address
    ret = IicWriteByte(Port, delay, addr|1);
    // send data
    inLen--;
    for(i = 0; ret >= 0 && i <= inLen; i++)
    {
      ret = IicReadByte(Port, delay, i == inLen);
      in[i] = ret;
    }
  }
  if (ret >= 0)
  {
    ret = IicStop(Port, delay);
  }
  if (ret < 0)
    IicReset(Port, delay);
  local_irq_restore(flags);
  return ret;
}
#endif

static RESULT IicPortSend(UBYTE Port, UBYTE speed, DATA8 *Buffer,
    UWORD OutLength, UWORD InLength)
{
  RESULT Result = OK;

  IicCtrl.data_package[Port].addr = Buffer[0];
  memcpy(&IicCtrl.data_package[Port].data[0], &Buffer[1], OutLength - 1);

  IicCtrl.data_package[Port].write_length = OutLength - 1;
  IicCtrl.data_package[Port].read_length = InLength;
  IicCtrl.data_package[Port].port = Port;

  IicCtrl.data_package[Port].nacked = 0;
  IicCtrl.data_package[Port].clock_state = 1;
  IicCtrl.data_package[Port].transfer_state = TRANSFER_START;
  iic_fiq_start_transfer(Port, (speed == 1 ? 4 : 50));

  return (Result);
}

static RESULT IicPortReceive(UBYTE Port, UBYTE *Buffer, UWORD InLength)
{
  RESULT Result = BUSY;

  if (IicCtrl.data_package[Port].transfer_state == TRANSFER_IDLE)
  {
    memcpy(Buffer, &IicCtrl.data_package[Port].data[0], InLength);

    if (IicCtrl.data_package[Port].nacked)
      Result = FAIL;
    else
      Result = OK;
  }
  else
  {
    Result = -IicCtrl.data_package[Port].transfer_state;
    IicCtrl.data_package[Port].transfer_state = TRANSFER_IDLE;
  }

  return (Result);
}

// DEVICE1 ********************************************************************

static int Device1Ioctl(struct inode *pNode, struct file *File,
    unsigned int Request, unsigned long Pointer)
{
  DEVCTL *DevCtl;
  DATA8 *cmd;
  DATA8 Port = 0;
  RESULT res;

  DevCtl = (DEVCTL *)Pointer;
  Port = DevCtl->Port;
  if (Port < 0 || Port >= INPUTS || (OpenedBy[Port] == NULL && Request != IIC_CONNECT))
    return -1;
  switch (Request)
  {
  case IIC_CONNECT:
    {
      if (OpenedBy[Port] != NULL)
        return -1;
      OpenedBy[Port] = File;
      IicPortEnable(Port);
      printk("Attach\n");
    }
    break;

  case IIC_DISCONNECT:
    {
      IicPortDisable(Port);
      OpenedBy[Port] = NULL;
    }
    break;

  case IIC_IO:
    {
      cmd = (DATA8 *) Pointer;
      if (cmd[1] == 1)
      {
        //unsigned long flags;
        int ret;
        //local_irq_save(flags);
        ret = IicTransaction(cmd[0], 4, cmd[4] << 1, cmd+5, (int)cmd[3], cmd+5, cmd[2]);
        //local_irq_restore(flags);
        if (ret < 0)
        {
          //IicStop(cmd[0], 5);
          //IicReset(cmd[0], 5);
          cmd[1] = (ret == -1 ? BUSY : FAIL);
        }
        else
          cmd[1] = OK;
      }
      else
      {
        IicPortSend(cmd[0], cmd[1], cmd + 4, (int) cmd[3] + 1, (int) cmd[2]);
        res = IicPortReceive((int) cmd[0], (void *) (cmd + 5), (int) cmd[2]);
        cmd[1] = (DATA8) res;
      }
    }
    break;
  }

  return (0);
}

static ssize_t Device1Write(struct file *File, const char *Buffer, size_t Count,
    loff_t *Data)
{
  int Lng = 0;

  Lng = Count;

  return (Lng);
}

static ssize_t Device1Read(struct file *File, char *Buffer, size_t Count,
    loff_t *Offset)
{
  int Lng = 0;

  return (Lng);
}

static ssize_t Device1Release(struct inode *Inode, struct file *File)
{
  // release any open devices
  int Port;
  for(Port = 0; Port < INPUTS; Port++)
    if (OpenedBy[Port] == File)
    {
      IicPortDisable(Port);
      OpenedBy[Port] = NULL;
    }
  return 0;
}


static const struct file_operations Device1Entries =
{
    .owner = THIS_MODULE,
    .read = Device1Read,
    .write = Device1Write,
    .ioctl = Device1Ioctl,
    .release = Device1Release
};

static struct miscdevice Device1 =
{
    MISC_DYNAMIC_MINOR,
    DEVICE1_NAME,
    &Device1Entries
};

static int Device1Init(void)
{
  int Result = -1;
  UBYTE Port;

  Result = misc_register(&Device1);
  if (Result)
  {
    printk("  %s device register failed\n", DEVICE1_NAME);
  }
  else
  {
    IicCtrl.port_enabled = 0;

    for (Port = 0; Port < INPUTS; Port++)
    {
      IicCtrl.data_package[Port].transfer_state = TRANSFER_IDLE;
      if (Port == DEBUG_UART)
      {
        PINLow(Port, IIC_PORT_BUFFER_CTRL);
        PINOutput(Port, IIC_PORT_BUFFER_CTRL);
      }
    }
    fiq_acquire();

#ifdef DEBUG
    printk("  %s device register succes\n",DEVICE1_NAME);
#endif
  }
  printk("IIC_IO %x\n", IIC_IO);
  printk("IIC_CONNECT %x\n", IIC_CONNECT);
  printk("IIC_DISCONNECT %x\n", IIC_DISCONNECT);
  return (Result);
}

static void Device1Exit(void)
{

  fiq_release();
  misc_deregister(&Device1);
#ifdef DEBUG
  printk("  %s device unregistered\n",DEVICE1_NAME);
#endif
}

// MODULE *********************************************************************


module_param (HwId, charp, 0);


static int ModuleInit(void)
{
  Hw = HWID;

  if (Hw < PLATFORM_START)
  {
    Hw = PLATFORM_START;
  }
  if (Hw > PLATFORM_END)
  {
    Hw = PLATFORM_END;
  }
  printk("platform %d\n", Hw);

#ifdef DEBUG
  printk("%s init started\n",MODULE_NAME);
#endif
  if (request_mem_region(DA8XX_GPIO_BASE, 0xD8, MODULE_NAME) >= 0)
  {
    GpioBase = (void*) ioremap(DA8XX_GPIO_BASE, 0xD8);
    if (GpioBase != NULL)
    {
#ifdef DEBUG
      printk("%s gpio address mapped\n",MODULE_NAME);
#endif

      InitGpio();

      Device1Init();
    }
  }

  return (0);
}

static void ModuleExit(void)
{
#ifdef DEBUG
  printk("%s exit started\n",MODULE_NAME);
#endif

  Device1Exit();

  iounmap(GpioBase);
}

