// Automatically generated C++ file on Wed Nov 25 16:45:58 2026
//
// To build with Digital Mars C++ Compiler: 
//
//    dmc -mn -WD -o flyback_x1.cpp kernel32.lib

#include <malloc.h>

extern "C" __declspec(dllexport) void (*Display)(const char *format, ...)       = 0; // works like printf()
extern "C" __declspec(dllexport) void (*EXIT)(const char *format, ...)          = 0; // print message like printf() but exit(0) afterward
extern "C" __declspec(dllexport) const double *DegreesC                         = 0; // pointer to current circuit temperature
extern "C" __declspec(dllexport) const int *StepNumber                          = 0; // pointer to current step number
extern "C" __declspec(dllexport) const int *NumberSteps                         = 0; // pointer to estimated number of steps
extern "C" __declspec(dllexport) const char* const *InstanceName                = 0; // pointer to address of instance name
extern "C" __declspec(dllexport) const char *QUX                                = 0; // path to QUX.exe
extern "C" __declspec(dllexport) const bool *ForKeeps                           = 0; // pointer to whether being evaluated non-hypothetically
extern "C" __declspec(dllexport) const bool *HoldICs                            = 0; // pointer to whether instance initial conditions are being held
extern "C" __declspec(dllexport) const void *GUI_HWND                           = 0; // pointer to Window handle of QUX.exe
extern "C" __declspec(dllexport) const double *CKTtime                          = 0;
extern "C" __declspec(dllexport) const double *CKTdelta                         = 0;
extern "C" __declspec(dllexport) const int *IntegrationOrder                    = 0;
extern "C" __declspec(dllexport) const char *InstallDirectory                   = 0;
extern "C" __declspec(dllexport) double (*EngAtof)(const char **string)         = 0;
extern "C" __declspec(dllexport) const char *(*BinaryFormat)(unsigned int data)                          = 0; // BinaryFormat(0x1C) returns "0b00011100"
extern "C" __declspec(dllexport) const char *(*EngFormat   )(double x, const char *units, int numDgts)   = 0; // EngFormat(1e-6, "s", 6) returns "1�s"
extern "C" __declspec(dllexport) int (*DFFT)(struct sComplex *u, bool inv, unsigned int N, double scale) = 0; // Discrete Fast Fourier Transform
extern "C" __declspec(dllexport) void (*bzero)(void *ptr, unsigned int count)   = 0;

// #define DEBUG_MSG

union uData
{
   bool b;
   char c;
   unsigned char uc;
   short s;
   unsigned short us;
   int i;
   unsigned int ui;
   float f;
   double d;
   long long int i64;
   unsigned long long int ui64;
   char *str;
   unsigned char *bytes;
};

// int DllMain() must exist and return 1 for a process to load the .DLL
// See https://docs.microsoft.com/en-us/windows/win32/dlls/dllmain for more information.
int __stdcall DllMain(void *module, unsigned int reason, void *reserved) { return 1; }

// #undef pin names lest they collide with names in any header file(s) you might include.
#undef DRIVE
#undef SET
#undef CS
#undef VS
#undef CLK

struct sFLYBACK_X1
{
  double tblank;
  bool stepped, killed;
  double t_prev_step;  // start of previous control time step 
  double t_prev_pulse;  // previous pulse width
  int skip_next;  // number of future pulses to skip (for startup)
};

void init_sFLYBACK_X1(struct sFLYBACK_X1 *s) {
   s->tblank = 5e-7;
   s->stepped = false;
   s->killed = false;
   s->t_prev_step = 0;
   s->t_prev_pulse = 0;
   s->skip_next = 0;
}

extern "C" __declspec(dllexport) void flyback_x1(struct sFLYBACK_X1 **opaque, double t, union uData *data)
{
   double  SET   = data[0].d; // input
   double  CS    = data[1].d; // input
   double  VS    = data[2].d; // input
   bool    CLK   = data[3].b; // input
   double &DRIVE = data[4].d; // output

   double i_pri_max = 2;
   
   const double N = 10;  // Ns / Np
   const double v_diode = 0;  // secondary diode forward voltage drop
   const double v_trans = 22;  // transformer primary voltage
   const double R_CS = 0.5;  // current sense shunt resistor value
   const double DRIVE_HIGH = 3.3;
   const double DRIVE_LOW = 0.0;

   if(!*opaque)
   {
      *opaque = (struct sFLYBACK_X1 *) malloc(sizeof(struct sFLYBACK_X1));
      init_sFLYBACK_X1(*opaque);
   }
   struct sFLYBACK_X1 *inst = *opaque;

   double i_pri = CS / R_CS;

   // SYNCHRONOUS control step
   if (CLK && !inst->stepped) {
      inst->stepped = true;
      // skip cycles if necessary, or evaluate control step.
      if (inst->skip_next > 0) {
         inst->skip_next--;
      } else {
         inst->killed = false;

         // enable pulse if target voltage has not yet been reached
         double err = SET - (VS * 1000);
         if (err > 0) DRIVE = DRIVE_HIGH; else DRIVE=DRIVE_LOW;
         
         inst->t_prev_step = t;
      }
   } else if (!CLK && inst->stepped) {
      inst->stepped = false;
      DRIVE = DRIVE_LOW;
   }

   // ASYNCHRONOUS peak current regulation
   if (i_pri > i_pri_max && ((t - inst->t_prev_step) > inst->tblank) && !inst->killed) {
      DRIVE = DRIVE_LOW;
      inst->killed = true;
      inst->t_prev_pulse = t - inst->t_prev_step;

      // If the previous pulse was killed immedietly after blanking period, skip the next few pulses
      if (inst->t_prev_pulse <= 1.05 * inst->tblank) {
         inst->skip_next = 3;
         #ifdef DEBUG_MSG
         Display("t=%e, t_pulse: %e ", t, inst->t_prev_pulse);
         Display("(skipping next %d)", inst->skip_next);
         Display(",\t");
         #endif
      }
   }

}

// set max step size to 1/20 of blanking period
extern "C" __declspec(dllexport) double MaxExtStepSize(struct sFLYBACK_X1 *inst, double t)
{
   return inst->tblank / 20; // implement a good choice of max timestep size that depends on struct sFLYBACK_X1
}

extern "C" __declspec(dllexport) void Destroy(struct sFLYBACK_X1 *inst)
{
   free(inst);
}
