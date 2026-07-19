using System;
using System.IO;
using Gtk;
using System.Diagnostics;

enum Estado
{
    Listo,
    Trabajo,
    EsperandoDescanso,
    Descanso,
    EsperandoTrabajo
}

class Configuracion
{
    // Datos por defecto, se pueden sobreescribir en el archivo de configuración
    public string IconoTrabajo = "/home/due204/Cs/pomodoro/tomate-rojo.png";
    public string IconoDescanso = "/home/due204/Cs/pomodoro/tomate-verde.png";

    public int TiempoTrabajo = 25;
    public int TiempoDescanso = 5;

    public string Alarma = "";

    public static Configuracion Cargar(string archivo)
    {
        Configuracion cfg = new Configuracion();

        if (!File.Exists(archivo))
        {
            Console.WriteLine($"No existe el archivo {archivo}, usando valores por defecto.");

            return cfg;
        }

        string[] lineas = File.ReadAllLines(archivo);

        foreach (string linea in lineas)
        {
            string l = linea.Trim();

            if (l.Length == 0)
                continue;

            if (l.StartsWith("#"))
                continue;

            string[] partes = l.Split('=', 2);

            if (partes.Length != 2)
                continue;

            string clave = partes[0].Trim();
            string valor = partes[1].Trim();

            switch (clave)
            {
                case "icono_trabajo":
                    cfg.IconoTrabajo = valor;
                    break;

                case "icono_descanso":
                    cfg.IconoDescanso = valor;
                    break;

                case "tiempo_trabajo":
                    cfg.TiempoTrabajo = LeerEntero(valor, cfg.TiempoTrabajo);
                    break;

                case "tiempo_descanso":
                    cfg.TiempoDescanso = LeerEntero(valor, cfg.TiempoDescanso);
                    break;

                case "alarma":
                    cfg.Alarma = valor;
                    break;
            }
        }

        return cfg;
    }

    private static int LeerEntero(string valor, int valorPorDefecto)
    {
        try
        {
            return Convert.ToInt32(valor);
        }
        catch
        {
            return valorPorDefecto;
        }
    }
}

class Program
{
    private static StatusIcon icono;

    private static uint timerId = 0;

    private static int segundosRestantes = 0;

    private static Estado estado = Estado.Listo;

    private static Configuracion config;

    private static Process? procesoAlarma;

    private static void Main()
    {
        string archivoConfig = Path.Combine(AppDomain.CurrentDomain.BaseDirectory, "pomodoro.conf");

        config = Configuracion.Cargar(archivoConfig);

        Console.WriteLine($"Trabajo: {config.TiempoTrabajo} minutos");

        Console.WriteLine($"Descanso: {config.TiempoDescanso} minutos");

        Gtk.Application.Init();

        icono = new StatusIcon();

        icono.Pixbuf = new Gdk.Pixbuf(config.IconoTrabajo);

        icono.Visible = true;

        icono.TooltipText = "Pomodoro listo - Click para iniciar";

        icono.Activate += OnIconClick;

        icono.PopupMenu += OnPopupMenu;

        Gtk.Application.Run();
    }

    private static void OnIconClick(object? sender, EventArgs e)
    {
        DetenerAlarma();

        switch (estado)
        {
            case Estado.Listo:
                IniciarTrabajo();
                break;

            case Estado.EsperandoDescanso:
                IniciarDescanso();
                break;

            case Estado.EsperandoTrabajo:
                IniciarTrabajo();
                break;
        }
    }

    static void IniciarTrabajo()
    {
        estado = Estado.Trabajo;

        segundosRestantes = config.TiempoTrabajo * 60;

        icono.Pixbuf = new Gdk.Pixbuf(config.IconoTrabajo);

        icono.TooltipText = $"Trabajo: {FormatearTiempo(segundosRestantes)}";

        Console.WriteLine("Trabajo iniciado");

        timerId = GLib.Timeout.Add(1000, Tick);
    }

    static void IniciarDescanso()
    {
        estado = Estado.Descanso;

        segundosRestantes = config.TiempoDescanso * 60;

        icono.Pixbuf = new Gdk.Pixbuf(config.IconoDescanso);

        icono.TooltipText = $"Descanso: {FormatearTiempo(segundosRestantes)}";

        Console.WriteLine("Descanso iniciado");

        timerId = GLib.Timeout.Add(1000, Tick);
    }

    static bool Tick()
    {
        string textoEstado;

        if (estado == Estado.Trabajo)
            textoEstado = "Trabajo";
        else
            textoEstado = "Descanso";

        icono.TooltipText = $"{textoEstado}: {FormatearTiempo(segundosRestantes)}";

        Console.WriteLine($"{textoEstado}: {FormatearTiempo(segundosRestantes)}");

        segundosRestantes--;

        if (segundosRestantes < 0)
        {
            timerId = 0;

            try
            {
                IniciarAlarma();
            }
            catch
            {
            }

            if (estado == Estado.Trabajo)
            {
                estado = Estado.EsperandoDescanso;

                icono.Pixbuf = new Gdk.Pixbuf(config.IconoDescanso);

                icono.TooltipText = "Trabajo terminado - Click para descansar";

                Console.WriteLine("Trabajo terminado");
            }
            else
            {
                estado = Estado.EsperandoTrabajo;

                icono.Pixbuf = new Gdk.Pixbuf(config.IconoTrabajo);

                icono.TooltipText = "Descanso terminado - Click para estudiar";

                Console.WriteLine("Descanso terminado");
            }

            return false;
        }

        return true;
    }

    static void OnPopupMenu(object o, PopupMenuArgs args)
    {
        Menu menu = new Menu();

        MenuItem salir = new MenuItem("Salir");

        salir.Activated += OnSalir;

        menu.Append(salir);

        menu.ShowAll();

        menu.Popup();
    }

    static void OnSalir(object? sender, EventArgs e)
    {
        Console.WriteLine("Saliendo...");

        DetenerAlarma();

        if (timerId != 0)
        {
            GLib.Source.Remove(timerId);
            timerId = 0;
        }

        icono.Visible = false;

        Gtk.Application.Quit();
    }

    static string FormatearTiempo(int segundos)
    {
        int minutos = segundos / 60;
        int seg = segundos % 60;

        return $"{minutos:D2}:{seg:D2}";
    }

    static void IniciarAlarma()
    {
        try
        {
            if (config.Alarma.Trim() == "")
                return;

            if (procesoAlarma != null && !procesoAlarma.HasExited)
                return;

            procesoAlarma = Process.Start("mplayer", $"\"{config.Alarma}\"");
        }
        catch (Exception ex)
        {
            Console.WriteLine($"Error reproduciendo alarma: {ex.Message}");
        }
    }

    static void DetenerAlarma()
    {
        try
        {
            if (procesoAlarma != null && !procesoAlarma.HasExited)
            {
                procesoAlarma.Kill();
                procesoAlarma.Dispose();
                procesoAlarma = null;
            }
        }
        catch (Exception ex)
        {
            Console.WriteLine($"Error deteniendo alarma: {ex.Message}");
        }
    }
}
