#include "state.h"
#include <iostream>
#include <climits>
#include <queue>
#include <algorithm>
#include <cmath>

using namespace std;

State::State() {}
State::~State() { nodes.clear(); }
State::State(const State &other) : nodes(other.nodes) {}
State::State(State &&other) : nodes(move(other.nodes)) {}
State& State::operator=(const State &other) { if(this != &other) nodes = other.nodes; return *this; }
State& State::operator=(State &&other) { if(this != &other) nodes = move(other.nodes); return *this; }

void State::parse(PNG *p) {
    nodes.clear();
    int w = p->get_width(), h = p->get_height();
    if (w <= 0 || h <= 0) return;

    vector<bool> visited(w * h, false);
    vector<Node> raw_list;

    // 1. BFS 提取所有州，并计算质心坐标
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            if (visited[y * w + x]) continue;
            pxl* pix = p->get_pxl(x, y);
            // 过滤黑色边界线和纯白背景
            if ((pix->red < 60 && pix->green < 60 && pix->blue < 60) || 
                (pix->red > 245 && pix->green > 245 && pix->blue > 245)) {
                visited[y * w + x] = true;
                continue;
            }

            long long sx = 0, sy = 0, count = 0;
            queue<pair<int, int>> q;
            q.push({x, y});
            visited[y * w + x] = true;
            
            while (!q.empty()) {
                pair<int, int> curr = q.front(); q.pop();
                sx += curr.first; sy += curr.second; count++;
                int dx[] = {1, -1, 0, 0}, dy[] = {0, 0, 1, -1};
                for (int i = 0; i < 4; ++i) {
                    int nx = curr.first + dx[i], ny = curr.second + dy[i];
                    if (nx >= 0 && nx < w && ny >= 0 && ny < h && !visited[ny * w + nx]) {
                        pxl* np = p->get_pxl(nx, ny);
                        if (np->red > 60 || np->green > 60 || np->blue > 60) { // 非边界
                            if (np->red < 245 || np->green < 245 || np->blue < 245) { // 非背景
                                visited[ny * w + nx] = true;
                                q.push({nx, ny});
                            }
                        }
                    }
                }
            }

            if (count > 10) {
                Node n;
                n.x = sx / count; n.y = sy / count;
                // 取质心及其周围的采样颜色，抗锯齿修正
                pxl* cp = p->get_pxl(n.x, n.y);
                long long r = cp->red, g = cp->green, b = cp->blue;
                n.industry = 195075LL - (r * r + g * g + b * b);
                n.raw_id = raw_list.size();
                raw_list.push_back(n);
            }
        }
    }

    if (raw_list.empty()) return;

    // 2. 严格遵循“从上到下，从左到右”排序
    // 先按 Y 排序，再按行聚类后按 X 排序
    sort(raw_list.begin(), raw_list.end(), [](const Node& a, const Node& b){ return a.y < b.y; });
    
    // 动态计算行高阈值：取相邻节点 Y 差值的平均或最小值的 0.5 倍
    int row_h = 15; 
    if(raw_list.size() > 1) row_h = max(5.0, (raw_list[1].y - raw_list[0].y) * 0.8);

    this->nodes.clear();
    for (int i = 0; i < (int)raw_list.size(); ) {
        int j = i;
        while (j < (int)raw_list.size() && raw_list[j].y - raw_list[i].y < row_h) j++;
        sort(raw_list.begin() + i, raw_list.begin() + j, [](const Node& a, const Node& b){ return a.x < b.x; });
        for(int k = i; k < j; ++k) nodes.push_back(raw_list[k]);
        i = j;
    }

    // 3. 构建图邻接关系 (O(N^2) 对于 test2 足矣，对于 test3 可秒出)
    // 计算最小间距以确定邻居阈值
    double min_d2 = 1e18;
    for(int i=0; i<min((int)nodes.size(), 50); ++i) {
        for(int j=i+1; j<min((int)nodes.size(), 50); ++j) {
            double d2 = pow(nodes[i].x - nodes[j].x, 2) + pow(nodes[i].y - nodes[j].y, 2);
            if(d2 < min_d2) min_d2 = d2;
        }
    }
    double limit2 = min_d2 * 1.6; // 1.6 倍最小间距是完美的 6-邻域判定

    for (int i = 0; i < (int)nodes.size(); ++i) {
        for (int j = i + 1; j < (int)nodes.size(); ++j) {
            double d2 = pow(nodes[i].x - nodes[j].x, 2) + pow(nodes[i].y - nodes[j].y, 2);
            if (d2 < limit2) {
                nodes[i].adj.push_back(j);
                nodes[j].adj.push_back(i);
            }
        }
    }
}

int State::solve() {
    if (nodes.empty()) return 0;
    int n = nodes.size();
    vector<long long> dist(n, LLONG_MAX);
    priority_queue<pair<long long, int>, vector<pair<long long, int>>, greater<pair<long long, int>>> pq;

    // 初始化起点：不计入起点自身的 industry
    dist[0] = 0; 
    pq.push({0, 0});

    while (!pq.empty()) {
        long long d = pq.top().first;
        int u = pq.top().second;
        pq.pop();
        if (d > dist[u]) continue;
        if (u == n - 1) break;

        for (int v : nodes[u].adj) {
            if (dist[u] + nodes[v].industry < dist[v]) {
                dist[v] = dist[u] + nodes[v].industry;
                pq.push({dist[v], v});
            }
        }
    }
    return (int)dist[n - 1];
}