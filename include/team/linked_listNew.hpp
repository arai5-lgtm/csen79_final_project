#ifndef LINKED_LIST_H
#define LINKED_LIST_H
#include <iostream>
#include <cstddef>
namespace team{
    template <typename C>
    class node
    {
    public:
        node(C init_data, node *link)
        {
            data = init_data;
            this->link = link;
            prevLink=nullptr;
        }
        node(C init_data)
        {
            data = init_data;
            this->link = nullptr;
            prevLink = nullptr;
        }
        node()
        {
            this->link = nullptr;
            prevLink = nullptr;
        }
        node *getLink()
        {
            return link;
        }
        node *getPrevLink(){
            return prevLink;
        }
        void setLink(node* link){
            this->link = link;
        }
        void setPrevLink(node* link){
            prevLink = link;
        }
        void setData(C data){
            this->data = data;
        }
        C& getData()
        {
            return data;
        }
        ~node()
        {
            link = NULL;
            prevLink=NULL;
        }

    private:
        C data;
        node *link;
        node *prevLink;
    };
    template <typename C>
    class LinkedList
    {
    public:
        LinkedList()
        {
            head_ptr = NULL;
            tail_ptr = NULL;
            numOfNodes = 0;
        }
        LinkedList(C init_data)
        {
            head_ptr = new node<C>(init_data);
            tail_ptr = head_ptr;
            numOfNodes = 1;
        }
        LinkedList& operator=(const LinkedList&) = delete;  // copying would share nodes, so it is not allowed
            // head_ptr = list.head_ptr;
            // tail_ptr = list.tail_ptr;
            // node<C>* currentNode = list.head_ptr;
            // while(currentNode!=NULL){
            //     node<C>* prevNode = currentNode;
            //     currentNode = currentNode->getLink();
            //     prevNode->setLink(currentNode);
            //     if(currentNode!=NULL){
            //         currentNode->setPrevLink(prevNode);
            //     }
            // }
        // LinkedList(LinkedList list){
        //     head_ptr = list.head_ptr;
        //     tail_ptr = list.tail_ptr;
        //     node<C>* currentNode = list.head_ptr;
        //     while(currentNode!=NULL){
        //         node<C>* prevNode = currentNode;
        //         currentNode = currentNode->getLink();
        //         prevNode->setLink(currentNode);
        //         if(currentNode!=NULL){
        //             currentNode->setPrevLink(prevNode);
        //         }
        //     }
        // }
        LinkedList(const LinkedList&) = delete;
        // Moving takes the other list's nodes and leaves it empty, so nothing is freed twice.
        LinkedList(LinkedList&& other) noexcept
            : head_ptr(other.head_ptr), tail_ptr(other.tail_ptr), numOfNodes(other.numOfNodes){
            other.head_ptr = nullptr;
            other.tail_ptr = nullptr;
            other.numOfNodes = 0;
        }
        LinkedList& operator=(LinkedList&& other) noexcept {
            if(this != &other){
                while(head_ptr != nullptr)
                    pop_front();
                head_ptr = other.head_ptr;
                tail_ptr = other.tail_ptr;
                numOfNodes = other.numOfNodes;
                other.head_ptr = nullptr;
                other.tail_ptr = nullptr;
                other.numOfNodes = 0;
            }
            return *this;
        }
        ~LinkedList(){
            node<C>* currentNode = head_ptr;
            while(currentNode!=NULL){
                node<C>* nextNode = currentNode->getLink();
                delete currentNode;
                currentNode = nextNode;
            }
            head_ptr=nullptr;
            tail_ptr=nullptr;
            numOfNodes = 0;
        }
        /*
        void move(node<C>*& otherHead){
            node<C>* currentNode = otherHead;
            while(currentNode!=NULL){
                addTailPointer(currentNode);
                currentNode=currentNode->getLink();
                ++numOfNodes;
            }
        }
        void move(LinkedList<C>& list){
            move(list.getHeadPointer());
            delete list;
        }
        void operator +=(LinkedList<C>& list){
            while(list.getHeadPointer()!=NULL){
                addTailPointer(list.getHeadPointer());
                list.pop_front();
            }
        }
        */
        C& front(){
            return head_ptr->getData();
        }
        void addHeadPointer(C init_data)
        {
            if (head_ptr == NULL)
            {
                node<C> *newNode = new node<C>(init_data, NULL);
                head_ptr = newNode;
                tail_ptr = newNode;
            }
            else
            {
                head_ptr = new node<C>(init_data, head_ptr);
                head_ptr->getLink()->setPrevLink(head_ptr);
            }
            ++numOfNodes;
        }
        node<C>*& getHeadPointer()
        {
            return head_ptr;
        }
        node<C>* addTailPointer(C init_data)
        {
            node<C> *newNode = new node<C>(init_data, NULL);
            if (tail_ptr != NULL){
                tail_ptr->setLink(newNode);
                tail_ptr->getLink()->setPrevLink(tail_ptr);
            }
            tail_ptr = newNode;
            if (head_ptr == NULL)
                head_ptr = tail_ptr;
            ++numOfNodes;
            return tail_ptr;
        }
        void pop_front(){
            if(head_ptr!=NULL){
                node<C>* temp = head_ptr;
                head_ptr=head_ptr->getLink();
                delete temp;
                if(head_ptr==NULL)
                    tail_ptr=NULL;
                else
                    head_ptr->setPrevLink(NULL);
                --numOfNodes;
            }
        }
        void erase(node<C>* handle){
            node<C>* prevNode = handle->getPrevLink();
            node<C>* nextNode = handle->getLink();
            if(prevNode!=NULL)
                prevNode->setLink(nextNode);
            else
                head_ptr = nextNode;
            if(nextNode!=NULL)
                nextNode->setPrevLink(prevNode);
            else
                tail_ptr = prevNode;
            delete handle;
            --numOfNodes;
        }
        C& get(node<C>* handle){
            return handle->getData();
        }
        bool isEmpty() const {
            return (numOfNodes == 0);
        }
        size_t getNumberOfNodes() const
        {
            return numOfNodes;
        }
    private:
        node<C> *head_ptr;
        node<C> *tail_ptr;
        size_t numOfNodes;
    };
}
#endif