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



#ifndef PCASM
#include  <asm/types.h>
#endif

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


#ifndef   PCASM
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

#else
// Keep Eclipse happy
#endif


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
    { GP1_0  , NULL, 0 }, // Pin 5  - Digital input   // CLOCK
    { GP0_15 , NULL, 0 }, // Pin 6  - Digital output  // DATA
  },
  { // Input port 2
    { GP8_14 , NULL, 0 }, // Buffer disable
    { GP8_3  , NULL, 0 }, // Pin 5  - Digital input   // CLOCK
    { GP0_13 , NULL, 0 }, // Pin 6  - Digital output  // DATA
  },
  { // Input port 3
    { GP7_9  , NULL, 0 }, // Buffer disable
    { GP1_12 , NULL, 0 }, // Pin 5  - Digital input   // CLOCK
    { GP1_14 , NULL, 0 }, // Pin 6  - Digital output  // DATA
  },
  { // Input port 4
    { GP7_10 , NULL, 0 }, // Buffer disable
    { GP1_11 , NULL, 0 }, // Pin 5  - Digital input   // CLOCK
    { GP1_15 , NULL, 0 }, // Pin 6  - Digital output  // DATA
  },
};


INPIN     FINALB_IicPortPin[][IIC_PORT_PINS] =
{
  { // Input port 1
    { GP8_11 , NULL, 0 }, // Buffer disable
    { GP1_0  , NULL, 0 }, // Pin 5  - Digital input   // CLOCK
    { GP0_15 , NULL, 0 }, // Pin 6  - Digital output  // DATA
  },
  { // Input port 2
    { GP8_14 , NULL, 0 }, // Buffer disable
    { GP8_3  , NULL, 0 }, // Pin 5  - Digital input   // CLOCK
    { GP0_13 , NULL, 0 }, // Pin 6  - Digital output  // DATA
  },
  { // Input port 3
    { GP7_9  , NULL, 0 }, // Buffer disable
    { GP1_12 , NULL, 0 }, // Pin 5  - Digital input   // CLOCK
    { GP1_14 , NULL, 0 }, // Pin 6  - Digital output  // DATA
  },
  { // Input port 4
    { GP7_10 , NULL, 0 }, // Buffer disable
    { GP1_11 , NULL, 0 }, // Pin 5  - Digital input   // CLOCK
    { GP1_15 , NULL, 0 }, // Pin 6  - Digital output  // DATA
  },
};


INPIN     FINAL_IicPortPin[][IIC_PORT_PINS] =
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


#define   PUDisable                     iowrite32(ioread32(da8xx_syscfg1_base + 0x0C) & ~0xFFFFFFFF,da8xx_syscfg1_base + 0x0C)

INPIN     *pIicPortPin[] =
{
  [FINAL]     =   (INPIN*)&FINAL_IicPortPin[0],    //  FINAL   platform
  [FINALB]    =   (INPIN*)&FINALB_IicPortPin[0],   //  FINALB  platform
  [EP2]       =   (INPIN*)&EP2_IicPortPin[0],      //  EP2     platform
};


//*****************************************************************************

static    void      __iomem *GpioBase;

void      SetGpio(int Pin)
{
  int     Tmp = 0;
  void    __iomem *Reg;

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
      Reg   =  da8xx_syscfg0_base + 0x120 + (MuxRegMap[Tmp].MuxReg << 2);

      *(u32*)Reg &=  MuxRegMap[Tmp].Mask;
      *(u32*)Reg |=  MuxRegMap[Tmp].Mode;
  #ifdef DEBUG
      printk("    GP%d_%-2d  0x%08X and 0x%08X or 0x%08X\n",(Pin >> 4),(Pin & 0x0F),(u32)Reg, MuxRegMap[Tmp].Mask, MuxRegMap[Tmp].Mode);
  #endif
    }
    else
    {
      printk("*   GP%d_%-2d  ********* ERROR not found *********\n",(Pin >> 4),(Pin & 0x0F));
    }
    // lock
    REGLock;
  }
}


void      InitGpio(void)
{
  int     Port;
  int     Pin;


  memcpy(IicPortPin,pIicPortPin[Hw],sizeof(EP2_IicPortPin));

#ifdef DEBUG
  printk("\n\n");
  printk("FINALB_IicPortPin            = %p\n",FINALB_IicPortPin);
  printk("pIicPortPin[Hw]              = %p\n",pIicPortPin[Hw]);
  printk("sizeof(INPIN)                = %d\n",sizeof(INPIN));
  printk("sizeof(EP2_IicPortPin)       = %d\n",sizeof(EP2_IicPortPin));

#endif

  if (memcmp((const void*)IicPortPin,(const void*)pIicPortPin[Hw],sizeof(EP2_IicPortPin)) != 0)
  {
    printk("%s IicPortPin tabel broken!\n",MODULE_NAME);
  }

  for (Port = 0;Port < NO_OF_IIC_PORTS;Port++)
  {
#ifdef DEBUG
    printk("  Iic   port %d\n",Port + 1);
#endif
    for (Pin = 0;Pin < IIC_PORT_PINS;Pin++)
    {
      if ((Port != DEBUG_UART) || (Pin != IIC_PORT_CLOCK))
      {
        if (IicPortPin[Port][Pin].Pin >= 0)
        {
          IicPortPin[Port][Pin].pGpio  =  (struct gpio_controller *__iomem)(GpioBase + ((IicPortPin[Port][Pin].Pin >> 5) * 0x28) + 0x10);
          IicPortPin[Port][Pin].Mask   =  (1 << (IicPortPin[Port][Pin].Pin & 0x1F));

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






#ifdef DEBUG_IIC_WRITE

#define   IICBUFFERSIZE    250
static    char IicBuffer[IICBUFFERSIZE];

#define   LOGPOOLSIZE       100000
ULONG     LogPointer = 0;
ULONG     LogOutPointer  =  0;
char      LogPool[LOGPOOLSIZE];

void      IicWrite(char *pString)
{
  ULONG   Tmp;

  while (*pString)
  {
    LogPool[LogPointer]  =  *pString;

    Tmp  =  LogPointer;
    Tmp++;
    if (Tmp >= LOGPOOLSIZE)
    {
      Tmp  =  0;
    }
    if (Tmp != LogOutPointer)
    {
      LogPointer  =  Tmp;
      pString++;

    }
    else
    {
      pString++;
    }
  }
}
#endif


UBYTE     IicConfigured[INPUTS];

// FIQ Interface **************************************************************

#ifndef   PCASM
#include  <linux/circ_buf.h>
#include  <linux/delay.h>
#endif

extern struct IIC_control_t IicCtrl;
extern void iic_fiq_start_transfer(unsigned int time, bool fiq_nirq);
extern void fiq_acquire(void);
extern void fiq_release(void);


static void IicPortDisable(UBYTE Port)
{

  IicCtrl.port_enabled &= ~(1 << Port);

  if (Port != DEBUG_UART)
  {
    PINHigh(Port,IIC_PORT_BUFFER_CTRL);
  }
  PINInput(Port,IIC_PORT_DATA);

}


static void IicPortEnable(UBYTE Port)
{
  SetGpio(IicPortPin[Port][IIC_PORT_CLOCK].Pin);

  PINLow(Port,IIC_PORT_BUFFER_CTRL);
  PINHigh(Port,IIC_PORT_CLOCK);
  PINHigh(Port,IIC_PORT_DATA);
  PINOutput(Port,IIC_PORT_BUFFER_CTRL);
  PINOutput(Port,IIC_PORT_CLOCK);
  PINOutput(Port,IIC_PORT_DATA);

  IicCtrl.data_package[Port].clock_state = 1;

  IicCtrl.port_enabled |=  (1 << Port);

}


static UBYTE IicPortBusy(UBYTE Port)
{
  UBYTE   Result = 0;

  if (IicCtrl.transfers_active)
  {
    Result  =  1;
  }

  return (Result);
}


static RESULT IicPortSend(UBYTE Port, DATA8 *Buffer, UWORD OutLength, UWORD InLength)
{
  RESULT  Result = OK;

  IicCtrl.data_package[Port].addr             =  Buffer[0];
  memcpy(&IicCtrl.data_package[Port].data[0], &Buffer[1], OutLength-1);

  IicCtrl.data_package[Port].write_length     =  OutLength - 1;
  IicCtrl.data_package[Port].read_length      =  InLength;
  IicCtrl.data_package[Port].port             =  Port;

  IicCtrl.data_package[Port].nacked           =  0;
  IicCtrl.data_package[Port].clock_state      =  1;
  IicCtrl.data_package[Port].transfer_state   =  TRANSFER_START;

  iic_fiq_start_transfer(50,1);


  return (Result);
}


static RESULT IicPortReceive(UBYTE Port,UBYTE *pTmpBuffer, UWORD InLength)
{
  RESULT  Result = BUSY;

  if (IicCtrl.data_package[Port].transfer_state == TRANSFER_IDLE)
  {
    memcpy(pTmpBuffer, &IicCtrl.data_package[Port].data[0], InLength);

    if (!(IicCtrl.data_package[Port].nacked))
    {
      Result  =  OK;
    }
    else
    {
      Result  =  FAIL;
    }
  }

  return (Result);
}


// DEVICE1 ********************************************************************


static int Device1Ioctl(struct inode *pNode, struct file *File, unsigned int Request, unsigned long Pointer)
{
  DEVCON  *pDevCon;
  IICDAT  *pIicDat;
  DATA8   Port = 0;
  RESULT res;
  int retryCnt;
  UWORD InLength;
  UWORD OutLength;

  switch (Request)
  {

    case IIC_SET_CONN :
    {
      pDevCon   =  (DEVCON*)Pointer;

      for (Port = 0;Port < INPUTS;Port++)
      {
        if ((*pDevCon).Connection[Port] == CONN_NXT_IIC)
        {
            //printk("SetConn mode %d\n", (*pDevCon).Mode[Port]);
          if (IicConfigured[Port] == 0)
          {
            IicConfigured[Port]        =  1;
            IicPortEnable(Port);
          }
        }
        else
        {
          if (IicConfigured[Port])
          {
            IicPortDisable(Port);
            IicConfigured[Port]        =  0;
          }
        }
      }

    }
    break;

    case IIC_SET :
    {
    }
    break;

    case IIC_SETUP :
    {

      pIicDat                     = (IICDAT*)Pointer;

      Port                        =  (*pIicDat).Port;
      // leJOS ensure result has a valid return value
      (*pIicDat).Result           =  BUSY;
      OutLength   =  (*pIicDat).WrLng;
      InLength    =  (*pIicDat).RdLng;
      if (OutLength > IIC_DATA_LENGTH)
      {
        OutLength =   IIC_DATA_LENGTH;
      }
      if (InLength > IIC_DATA_LENGTH)
      {
        InLength  =   IIC_DATA_LENGTH;
      }
      IicPortSend(Port, &(*pIicDat).WrData[0], OutLength, InLength);
      retryCnt = 0;
      while ((res = IicPortReceive(Port,(void*)&(*pIicDat).RdData[0], InLength)) == BUSY)
      {
        msleep(1);
        if (retryCnt++ > 1000)
        {
          res = -IicCtrl.data_package[Port].transfer_state;
          IicCtrl.data_package[Port].transfer_state = TRANSFER_IDLE;
          break;
        }
      }
      (*pIicDat).Result = res;
    }
    break;

    case IIC_READ_TYPE_INFO :
    {
    }
    break;

  }

  return (0);
}


static ssize_t Device1Write(struct file *File,const char *Buffer,size_t Count,loff_t *Data)
{
  int     Lng     = 0;

  Lng           =  Count;

  return (Lng);
}


static ssize_t Device1Read(struct file *File,char *Buffer,size_t Count,loff_t *Offset)
{
  int     Lng     = 0;

  return (Lng);
}


#define     SHM_LENGTH    (sizeof(IicDefault))
#define     NPAGES        ((SHM_LENGTH + PAGE_SIZE - 1) / PAGE_SIZE)


static    const struct file_operations Device1Entries =
{
  .owner        = THIS_MODULE,
  .read         = Device1Read,
  .write        = Device1Write,
  .ioctl        = Device1Ioctl,
};


static    struct miscdevice Device1 =
{
  MISC_DYNAMIC_MINOR,
  DEVICE1_NAME,
  &Device1Entries
};


static int Device1Init(void)
{
  int     Result = -1;
  UBYTE   Port;

  Result  =  misc_register(&Device1);
  if (Result)
  {
    printk("  %s device register failed\n",DEVICE1_NAME);
  }
  else
  {
      IicCtrl.port_enabled  = 0;

      for (Port = 0;Port < INPUTS;Port++)
      {
        IicConfigured[Port]                         =  0;
        IicCtrl.data_package[Port].transfer_state   =  TRANSFER_IDLE;
        if (Port == DEBUG_UART)
        {
          PINLow(Port,IIC_PORT_BUFFER_CTRL);
          PINOutput(Port,IIC_PORT_BUFFER_CTRL);
        }
      }
      fiq_acquire();


#ifdef DEBUG
      printk("  %s device register succes\n",DEVICE1_NAME);
#endif
  }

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


#ifndef PCASM
module_param (HwId, charp, 0);
#endif

static int ModuleInit(void)
{
  Hw  =  HWID;

  if (Hw < PLATFORM_START)
  {
    Hw  =  PLATFORM_START;
  }
  if (Hw > PLATFORM_END)
  {
    Hw  =  PLATFORM_END;
  }

#ifdef DEBUG
  printk("%s init started\n",MODULE_NAME);
#endif
  if (request_mem_region(DA8XX_GPIO_BASE,0xD8,MODULE_NAME) >= 0)
  {
    GpioBase  =  (void*)ioremap(DA8XX_GPIO_BASE,0xD8);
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

