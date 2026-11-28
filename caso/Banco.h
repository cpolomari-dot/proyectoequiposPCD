#include "Cuenta.h"
#include "Estadisticas.h"
#include "Contexto.h"      

class Banco {
public:
    //recibe los valores del proyecto (contexto)
    Banco(Contexto ctx, int cuentas, int distancia, int operaciones, int umbral);

    //cuerpo de los hilos del banco (clientes, auditor y nómina)
    void cliente(int i);      
    void auditor();
    // suma total de los saldos sirve para que podmaos utilizar invariane y vomprobar que la suma de los saldos es correcta y no hay errores en las transferencias
    long total() const;       

    //Cierre y comprobación de invariantes

	void cerrarAuditorYNomina(); // Indica a los hilos del auditor y de la nómina que deben detenerse y notifica a los hilos que están esperando en las condiciones de cierre
    void comprobarinvariantesFinales();
    long total() const;

    //Registro de ingresos y retiradas para el invariante suma

    void registrarIngreso(long cantidad);
	void registrarRetirada(long cantidad);


private:

	void comprobarInvariantesConCuentasBloqueadas(); // Comprobar las invariantes con todas las cuentas bloqueadas y registrar las violaciones en las estadísticas

    // Metodos para el auditor y la nomina
    Contexto ctx_;                  // acceso a config, estadísticas, traza y vigilante
    std::vector<Cuenta> cuentas_;   // las N cuentas del banco (cada una con 200 euros, su mutex y su variable de condición)
    int distancia_;                 //  separación entre las dos cuentas de cada cliente 
    int operaciones_;               // operaciones que hace cada cliente 
    int umbral_;                    // importe desde el que una transferencia es sospechosa
    bool carrera_;                  // true si se ha pasado --fallo carrera: las transferencias no cogen los mutex

    // Parámetros y referencias necesarias para auditor, nómina e invariantes

    int periodo_auditor_ = 20;
    bool fallo_inanicion_ = false;
    Estadisticas* estadisticas_ = nullptr; // O referencia inicializada en constructor

    // Sincronización para el cierre limpio de auditor y nómina

    std::mutex mtx_estado_;
    std::condition_variable cv_cierre_;
    bool detener_hilos_ = false;

    // Totales para comprobar: suma == 200*N + ingresos - retiradas

    std::mutex mtx_totales_;
    long long ingresos_ = 0;
    long long retiradas_ = 0;
};
};