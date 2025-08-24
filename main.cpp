// main.cpp — Recorte de segmentos de reta (Cohen–Sutherland, Liang–Barsky, Cyrus–Beck)
//
// Controles:
//   Botão ESQUERDO: clique 1 = início de segmento, clique 2 = fim.
//   Botão DIREITO: arrastar = define janela retangular.
//   Botão MEIO: clique múltiplo = define vértices do polígono (convexo).
//   Tecla ENTER = fecha polígono.
//   Tecla 1/2/3 = seleciona algoritmo (CS, LB, CB).
//   Tecla C = limpar segmentos.
//   Tecla H = mostrar/ocultar ajuda.
//   ESC = sair.
//
// Compilação e execução:
//   g++ main.cpp -o clip -lGL -lGLU -lglut
//   ./clip

int operationCount = 0; // Contador de operações realizadas (para comparação de algoritmos)

#include <GL/glut.h>
#include <vector>
#include <cmath>
#include <cstdio>
#include <string>
#include <algorithm>

// Estruturas básicas
struct Pt { float x, y; };      // Representa um ponto 2D
struct Seg { Pt a, b; };        // Representa um segmento de reta

// ---------- Estado global ----------
int winW = 900, winH = 600;     // Tamanho da janela

std::vector<Seg> segments;      // Lista de segmentos desenhados
bool drawingLine = false;       // Flag: usuário desenhando linha?
Pt tempStart, tempEnd;          // Pontos temporários ao desenhar linha

bool drawingWindow = false;     // Flag: usuário desenhando janela retangular?
Pt winA = {200, 150}, winB = {700, 450}; // Dois cantos do retângulo de recorte

bool polygonMode = false;       // Flag: modo de janela poligonal está ativo?
std::vector<Pt> clipPolygon;    // Vértices do polígono convexo de recorte
bool drawingPolygon = false;    // Flag: usuário está desenhando polígono?

// Seleção do algoritmo
enum Algo { CS=0, LB=1, CB=2 };
Algo currentAlgo = CS;          // Algoritmo atual
bool showHelp = true;           // Mostrar instruções na tela?

// ---------- Utilitários ----------
float fmin2(float a, float b){ return a < b ? a : b; }
float fmax2(float a, float b){ return a > b ? a : b; }

// Desenha texto na tela (HUD)
void drawText(float x, float y, const char* s) {
    glRasterPos2f(x, y);
    for(const char* p = s; *p; ++p)
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, *p);
}

// Retorna limites (xmin, xmax, ymin, ymax) do retângulo
void getClipBounds(float &xmin, float &xmax, float &ymin, float &ymax){
    xmin = fmin2(winA.x, winB.x);
    xmax = fmax2(winA.x, winB.x);
    ymin = fmin2(winA.y, winB.y);
    ymax = fmax2(winA.y, winB.y);
}

// ---------- Cohen–Sutherland ----------
enum OutCode { INSIDE=0, LEFT=1, RIGHT=2, BOTTOM=4, TOP=8 };

// Calcula outcode (posição relativa do ponto ao retângulo)
int computeOutCode(float x, float y, float xmin, float xmax, float ymin, float ymax){
    int code = INSIDE;
    if (x < xmin) code |= LEFT;
    else if (x > xmax) code |= RIGHT;
    if (y < ymin) code |= BOTTOM;
    else if (y > ymax) code |= TOP;
    return code;
}

// Algoritmo de recorte Cohen–Sutherland
bool clipCohenSutherland(const Seg& s, Seg& out){
    float xmin, xmax, ymin, ymax;
    getClipBounds(xmin, xmax, ymin, ymax);

    // Pontos do segmento
    float x0 = s.a.x, y0 = s.a.y;
    float x1 = s.b.x, y1 = s.b.y;

    //Calcula outcodes
    int out0 = computeOutCode(x0, y0, xmin, xmax, ymin, ymax);
    int out1 = computeOutCode(x1, y1, xmin, xmax, ymin, ymax);

    bool accept = false;

    while (true) {
        operationCount++; // Conta operações
        if (!(out0 | out1)) { accept = true; break; }   // Ambos dentro
        else if (out0 & out1) { accept = false; break; }// Ambos fora no mesmo lado
        else {
            // Pelo menos um ponto está fora → calcular interseção
            int outcodeOut = out0 ? out0 : out1;
            float x, y;
            if (outcodeOut & TOP) {
                x = x0 + (x1 - x0) * ((ymax - y0) / (y1 - y0)); y = ymax;
            } else if (outcodeOut & BOTTOM) {
                x = x0 + (x1 - x0) * ((ymin - y0) / (y1 - y0)); y = ymin;
            } else if (outcodeOut & RIGHT) {
                y = y0 + (y1 - y0) * ((xmax - x0) / (x1 - x0)); x = xmax;
            } else {
                y = y0 + (y1 - y0) * ((xmin - x0) / (x1 - x0)); x = xmin;
            }
            // Substitui ponto fora pelo ponto de interseção
            if (outcodeOut == out0) { x0=x; y0=y; out0=computeOutCode(x0,y0,xmin,xmax,ymin,ymax);}
            else { x1=x; y1=y; out1=computeOutCode(x1,y1,xmin,xmax,ymin,ymax);}
        }
    }
    if (accept) { out={{x0,y0},{x1,y1}}; return true; }
    return false;
}

// ---------- Liang–Barsky ----------
bool clipLiangBarsky(const Seg& s, Seg& out){
    float xmin, xmax, ymin, ymax;
    getClipBounds(xmin, xmax, ymin, ymax);

    float x0 = s.a.x, y0 = s.a.y;
    float x1 = s.b.x, y1 = s.b.y;
    float dx = x1 - x0, dy = y1 - y0;

    // p e q definem inequações de restrição
    float p[4] = {-dx, dx, -dy, dy};
    float q[4] = {x0 - xmin, xmax - x0, y0 - ymin, ymax - y0};

    float tin = 0.0f, tout = 1.0f;

    // itera sobre 4 bordas do retângulo
    for (int k=0; k<4; ++k){
        operationCount++;
        if (p[k] == 0.0f){
            if (q[k] < 0.0f) return false; // segmento paralelo fora
        } else {
            float t = q[k]/p[k];
            if (p[k] < 0.0f) { if (t > tin) tin = t; } // entrada
            else { if (t < tout) tout = t; }           // saída
            if (tin > tout) return false;              // rejeição
        }
    }
    // Calcula novos pontos recortados
    Pt A={x0+tin*dx,y0+tin*dy};
    Pt B={x0+tout*dx,y0+tout*dy};
    out={A,B}; return true;
}

// ---------- Cyrus–Beck (polígono convexo) ----------

// Verifica orientação (CW ou CCW) do polígono
float polygonOrientation(const std::vector<Pt>& poly){
    float sum = 0;
    int n = poly.size();
    for(int i=0;i<n;i++){
        Pt p1=poly[i], p2=poly[(i+1)%n];
        sum += (p2.x - p1.x) * (p2.y + p1.y);
    }
    return sum;
}

// Algoritmo Cyrus–Beck genérico para polígono convexo
bool clipCyrusBeckPolygon(const Seg& s, Seg& out, const std::vector<Pt>& poly){
    Pt P0=s.a,P1=s.b; Pt D={P1.x-P0.x,P1.y-P0.y};
    float tE=0.0f,tL=1.0f; int n=poly.size();

    //verifica a orientação do polígono
    bool ccw = polygonOrientation(poly) > 0;

    for(int i=0;i<n;i++){
        operationCount++;
        Pt Pe=poly[i]; Pt PeNext=poly[(i+1)%n];
        Pt edge={PeNext.x-Pe.x, PeNext.y-Pe.y};
        Pt N = ccw ? Pt{-edge.y, edge.x} : Pt{edge.y, -edge.x}; // normal interna depende da orientação

        float num=(N.x*(Pe.x-P0.x)+N.y*(Pe.y-P0.y));
        float den=(N.x*D.x+N.y*D.y);
        if(fabs(den)<1e-9){ if(num<0.0f) return false; } // paralelo fora
        else{
            float t=num/den;
            if(den>0.0f){ if(t<tL) tL=t; } // saída
            else{ if(t>tE) tE=t; }         // entrada
            if(tE>tL) return false;
        }
    }
    // calcula ponto de entrada e saída do segmento
    Pt A={P0.x+tE*D.x,P0.y+tE*D.y};
    Pt B={P0.x+tL*D.x,P0.y+tL*D.y};
    out={A,B}; return true;
}

// ---------- Seleção do algoritmo ----------
bool clipSegment(const Seg& s, Seg& out){
    if (polygonMode && clipPolygon.size()>=3){
        if (currentAlgo==CB)
            return clipCyrusBeckPolygon(s,out,clipPolygon);
        else return false; // CS e LB não suportam polígonos
    } else {
        switch(currentAlgo){
            case CS: return clipCohenSutherland(s,out);
            case LB: return clipLiangBarsky(s,out);
            case CB: // Usa Cyrus-Beck tratando retângulo como polígono de 4 vértices
                return clipCyrusBeckPolygon(s,out,
                    {{winA.x,winA.y},{winB.x,winA.y},{winB.x,winB.y},{winA.x,winB.y}});
        }
    }
    return false;
}

// ---------- Desenho ----------
void drawRectWire(float x0,float y0,float x1,float y1){
    glBegin(GL_LINE_LOOP);
    glVertex2f(x0,y0); glVertex2f(x1,y0);
    glVertex2f(x1,y1); glVertex2f(x0,y1);
    glEnd();
}
void drawPolygonWire(const std::vector<Pt>& poly){
    glBegin(GL_LINE_LOOP);
    for(auto &p:poly) glVertex2f(p.x,p.y);
    glEnd();
}

// Desenha segmentos originais (preto), em construção (cinza), e recortados (vermelho)
void drawSegments(){
    glLineWidth(1.0f); glColor3f(0.0,0.0,0.0);
    glBegin(GL_LINES);
    for(auto&s:segments){ glVertex2f(s.a.x,s.a.y); glVertex2f(s.b.x,s.b.y); }
    glEnd();

    if(drawingLine){
        glEnable(GL_LINE_STIPPLE); glLineStipple(1,0x0F0F);
        glColor3f(0.5,0.5,0.5);
        glBegin(GL_LINES); glVertex2f(tempStart.x,tempStart.y); glVertex2f(tempEnd.x,tempEnd.y); glEnd();
        glDisable(GL_LINE_STIPPLE);
    }

    glLineWidth(3.0f); glColor3f(0.9,0.2,0.2);
    glBegin(GL_LINES);
    for(auto&s:segments){ Seg c; if(clipSegment(s,c)){ glVertex2f(c.a.x,c.a.y); glVertex2f(c.b.x,c.b.y);} }
    glEnd();
}

// Desenha janela de recorte (retângulo ou polígono)
void drawWindow(){
    glLineWidth(2.0f); glColor3f(0.1,0.6,0.2);
    if(polygonMode){
        if(clipPolygon.size()>=2) drawPolygonWire(clipPolygon);
    } else {
        float xmin,xmax,ymin,ymax; getClipBounds(xmin,xmax,ymin,ymax);
        drawRectWire(xmin,ymin,xmax,ymax);
    }
}

// HUD de ajuda e status
void drawHUD(){
    if(!showHelp) return;
    glColor3f(0,0,0);
    std::string algoName=(currentAlgo==CS?"Cohen-Sutherland":currentAlgo==LB?"Liang-Barsky":"Cyrus-Beck");
    char buf[256];
    snprintf(buf,sizeof(buf),
        "[1/2/3] Algoritmo: %s | Esq: segmentos | Dir: janela retangular | Meio: janela poligono+ENTER | c: limpar | h: ajuda | ESC: sair",
        algoName.c_str());
    drawText(10,15,buf);

    if(polygonMode && currentAlgo!=CB){
        drawText(10,30,"Aviso: Apenas Cyrus-Beck funciona para poligono convexo.");
    }

    char buf2[128];
    snprintf(buf2, sizeof(buf2), "Operacoes nesta execucao: %d", operationCount);
    drawText(10, 45, buf2);
}

// ---------- GLUT ----------
void display(){
    glClear(GL_COLOR_BUFFER_BIT);
    operationCount = 0; // zera a cada redesenho
    drawSegments(); drawWindow(); drawHUD();
    glutSwapBuffers();
}
void reshape(int w,int h){
    winW=w; winH=h; glViewport(0,0,w,h);
    glMatrixMode(GL_PROJECTION); glLoadIdentity(); gluOrtho2D(0,w,h,0);
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
}
void mouse(int button,int state,int x,int y){
    if(button==GLUT_LEFT_BUTTON){
        if(state==GLUT_DOWN){
            if(!drawingLine){ drawingLine=true; tempStart={(float)x,(float)y}; tempEnd=tempStart; }
            else{ drawingLine=false; Seg s={tempStart,{(float)x,(float)y}};
                if(fabs(s.a.x-s.b.x)+fabs(s.a.y-s.b.y)>1.0f) segments.push_back(s); }
        }
    } else if(button==GLUT_RIGHT_BUTTON){
        if(state==GLUT_DOWN){
            polygonMode = false;
            clipPolygon.clear();
            drawingPolygon = false;
            drawingWindow = true;
            winA={(float)x,(float)y}; winB=winA;
        } else if(state==GLUT_UP){
            drawingWindow=false;
        }
    } else if(button==GLUT_MIDDLE_BUTTON){
        if(state==GLUT_DOWN){ polygonMode=true; drawingPolygon=true; clipPolygon.push_back({(float)x,(float)y}); }
    }
    glutPostRedisplay();
}
void motion(int x,int y){
    if(drawingLine){ tempEnd={(float)x,(float)y}; }
    if(drawingWindow){ winB={(float)x,(float)y}; }
    glutPostRedisplay();
}
void keyboard(unsigned char key,int,int){
    switch(key){
        case '1': currentAlgo=CS; break;
        case '2': currentAlgo=LB; break;
        case '3': currentAlgo=CB; break;
        case 'c': case 'C': segments.clear(); break;
        case 'h': case 'H': showHelp=!showHelp; break;
        case 13: // ENTER
            if(polygonMode && clipPolygon.size()>=3){
                drawingPolygon = false; // polígono fechado
            }
            break;
        case 27: exit(0);
    }
    glutPostRedisplay();
}

// ---------- main ----------
int main(int argc,char**argv){
    glutInit(&argc,argv);
    glutInitDisplayMode(GLUT_DOUBLE|GLUT_RGB);
    glutInitWindowSize(winW,winH);
    glutCreateWindow("Recorte de Segmentos - CS / LB / CB (retangulo e poligono)");

    glClearColor(1,1,1,1);
    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutMouseFunc(mouse);
    glutMotionFunc(motion);
    glutKeyboardFunc(keyboard);

    glutMainLoop();
    return 0;
}
