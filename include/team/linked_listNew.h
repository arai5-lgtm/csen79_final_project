#ifndef LINKED_LIST_H
#define LINKED_LIST_H
    template<typename C>
    class node{
        public:
            node(C init_data,node* link){
                data=init_data;
                this->link = link;
            }
            node(C init_data){
                data = init_data;
                this->link = NULL;
            }
            node(){
                data = NULL;
                this->data =NULL;
            }
        private:
            C data;
            node* link;
    };
    template<typename C>
    class LinkedList{
        public:
            LinkedList(){
                head_ptr = NULL;
                tail_ptr = NULL;
            }
            LinkedList(C init_data){
                addHeadPointer(init_data);
            }
            void addHeadPointer(C init_data){
                if(head_ptr==NULL){
                    node<C>* newNode = new node(init_data,NULL);
                    head_ptr = newNode;
                    tail_ptr = newNode;
                }else{
                    head_ptr = new node(init_data,head_ptr);
                }
            }
            node<C>* getHeadPointer(){
                return head_ptr;
            }
            void addTailPointer(C init_data){
                node<C>* newNode = new node(init_data,NULL);
                if(tail_ptr!=NULL)
                    tail_ptr->link = newNode;
                tail_ptr=newNode;
                if(head_ptr==NULL) head_ptr=tail_ptr;
            }
            void deletePointer(C theData){
                node<C>* currentNode = head_ptr;
                while(currentNode!=NULL){
                    if(currentNode->data == theData){
                        if(currentNode==head_ptr)
                            head_ptr=head_ptr->link;
                    }
                    if(currentNode->link != NULL && currentNode->link->data == theData){
                        node<C>* deleteNode = currentNode->link;
                        currentNode->link=currentNode->link->link;
                        delete deleteNode;
                        break;
                    }
                    currentNode=currentNode->link;
                }
            }
            node<C>* getPointer(C theData){
                node<C>* currentNode = head_ptr;
                while(currentNode!=NULL){
                    if(currentNode->data == theData)
                        return currentNode;
                    currentNode=currentNode->link;
                }
                return NULL;
            }
            size_t getNumberOfNodes(){
                node<C>* currentNode = head_ptr;
                size_t count = 0;
                while(currentNode!=NULL){
                    ++count;
                }
                return count;
            }
            void printPointers(){
                node<C>* currentNode = head_ptr;
                while(currentNode!=NULL){
                    std::cout << "Data: " << currentNode->data << endl;
                    currentNode=currentNode->link;
                }
            }
        private:
            node* head_ptr;
            node* tail_ptr;
    };
#endif
